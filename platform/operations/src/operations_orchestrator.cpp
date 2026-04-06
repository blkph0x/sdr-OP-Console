#include "sdr/platform/operations/operations_orchestrator.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace sdr::platform::operations {
namespace {
[[nodiscard]] timing::ActivityObservation to_observation(const DetectionWorkItem& item, int minute_of_day_utc) {
    return timing::ActivityObservation {
        item.snapshot.center_frequency_hz,
        minute_of_day_utc,
        std::max(0.0, item.snapshot.dwell_ms / 1000.0),
        std::clamp((item.snapshot.snr_db + 10.0) / 35.0, 0.0, 1.0)
    };
}

[[nodiscard]] std::vector<timing::ScheduledTarget> apply_geo_bias(const timing::GeoTimingService& geo_timing_service,
                                                                  const timing::ReceiverLocation& location,
                                                                  int minute_of_day_utc,
                                                                  int day_of_year,
                                                                  std::vector<timing::ScheduledTarget> scheduled) {
    std::vector<timing::GeoScheduledScan> geo_scans;
    geo_scans.reserve(scheduled.size());
    for (const auto& target : scheduled) {
        geo_scans.push_back(timing::GeoScheduledScan {
            target.frequency_hz,
            target.score,
            target.frequency_hz >= 137.0e6 && target.frequency_hz <= 138.0e6,
            false,
            target.frequency_hz >= 137.0e6 && target.frequency_hz <= 138.0e6,
            target.label
        });
    }

    const auto biased = geo_timing_service.apply_location_bias(location, minute_of_day_utc, day_of_year, std::move(geo_scans));
    std::vector<timing::ScheduledTarget> rescored;
    rescored.reserve(biased.size());

    for (const auto& geo : biased) {
        auto found = std::find_if(scheduled.begin(), scheduled.end(), [&geo](const auto& target) {
            return std::fabs(target.frequency_hz - geo.frequency_hz) < 1.0;
        });
        if (found == scheduled.end()) {
            continue;
        }
        auto updated = *found;
        updated.score = geo.score_bias;
        updated.reasons.push_back(geo.reason);
        rescored.push_back(std::move(updated));
    }

    std::sort(rescored.begin(), rescored.end(), [](const auto& lhs, const auto& rhs) {
        if (lhs.score == rhs.score) {
            return lhs.frequency_hz < rhs.frequency_hz;
        }
        return lhs.score > rhs.score;
    });
    return rescored;
}
}

OperationsOrchestrator::OperationsOrchestrator(const integration::IntelligentSignalPipeline& signal_pipeline,
                                               const timing::GeoTimingService& geo_timing_service,
                                               const timing::SatellitePassService& satellite_pass_service,
                                               const analysis::UnknownSignalWorkbench& unknown_signal_workbench,
                                               const weather::WeatherImagePipeline& weather_image_pipeline)
    : signal_pipeline_(signal_pipeline)
    , geo_timing_service_(geo_timing_service)
    , satellite_pass_service_(satellite_pass_service)
    , unknown_signal_workbench_(unknown_signal_workbench)
    , weather_image_pipeline_(weather_image_pipeline) {
}

OperationsPlan OperationsOrchestrator::build_plan(const OperationsContext& context,
                                                  const audio::VoiceOutputProfile& voice_profile,
                                                  timing::TransmissionHistoryStore* history_store) const {
    OperationsPlan plan;

    timing::SmartScanScheduler scheduler;
    for (const auto& target : context.timed_targets) {
        scheduler.add_target(target);
        if (history_store != nullptr && history_store->is_open()) {
            scheduler.set_historical_activity(history_store->build_profile(target.frequency_hz, context.minute_of_day_utc));
        }
    }
    for (const auto& window : context.scan_windows) {
        scheduler.add_window(window);
    }
    for (const auto& satellite : context.weather_satellites) {
        timing::PassPredictionRequest request;
        request.location = context.receiver_location;
        request.profile = satellite;
        request.start_minute_utc = context.minute_of_day_utc;
        request.duration_minutes = 180;
        request.day_of_year = context.day_of_year;
        auto predicted = satellite_pass_service_.predict_passes(request);
        for (const auto& pass : predicted) {
            scheduler.add_predicted_pass(pass);
            plan.predicted_passes.push_back(pass);
        }
    }

    plan.scheduled_targets = apply_geo_bias(geo_timing_service_,
                                            context.receiver_location,
                                            context.minute_of_day_utc,
                                            context.day_of_year,
                                            scheduler.build_plan(context.minute_of_day_utc));

    for (const auto& detection : context.detections) {
        if (history_store != nullptr && history_store->is_open() && detection.persist_history) {
            history_store->record_observation(to_observation(detection, context.minute_of_day_utc));
        }

        DecodeAction action;
        action.plan = signal_pipeline_.build_plan(detection.snapshot,
                                                  voice_profile,
                                                  detection.current_decoder_id,
                                                  detection.current_decoder_confidence,
                                                  detection.seconds_since_last_success);

        if (action.plan.classification.confidence < 0.45 || !action.plan.arbitration.primary.has_value()) {
            if (!detection.recovered_bits.empty()) {
                action.unknown_signal_report = unknown_signal_workbench_.analyze_bits(detection.recovered_bits);
                action.notes.push_back("unknown-signal workbench engaged due to low decode confidence");
            } else {
                action.notes.push_back("low-confidence detection had no recovered bits for workbench analysis");
            }
        }

        if (action.plan.arbitration.primary.has_value()) {
            std::ostringstream note;
            note << "decoder=" << action.plan.arbitration.primary->decoder_id
                 << " confidence=" << action.plan.classification.confidence;
            action.notes.push_back(note.str());
        }

        plan.decode_actions.push_back(std::move(action));
    }

    for (const auto& capture : context.weather_captures) {
        plan.weather_products.push_back(weather_image_pipeline_.assemble(capture.product_id,
                                                                        capture.lines,
                                                                        capture.contrast_enhance));
    }

    if (!plan.predicted_passes.empty()) {
        plan.operator_notes.push_back("satellite pass prediction injected into scan planning");
    }
    if (!plan.weather_products.empty()) {
        plan.operator_notes.push_back("weather image products assembled for archive and UI render");
    }
    if (std::any_of(plan.decode_actions.begin(), plan.decode_actions.end(), [](const auto& action) {
            return action.unknown_signal_report.has_value();
        })) {
        plan.operator_notes.push_back("unknown-signal triage was triggered for at least one low-confidence detection");
    }
    if (history_store != nullptr && history_store->is_open()) {
        plan.operator_notes.push_back("historical transmission memory contributed to scheduling and was updated with new detections");
    }

    return plan;
}

} // namespace sdr::platform::operations
