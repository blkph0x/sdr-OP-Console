#include "sdr/platform/analysis/unknown_signal_workbench.hpp"
#include "sdr/platform/audio/voice_routing_service.hpp"
#include "sdr/platform/integration/intelligent_signal_pipeline.hpp"
#include "sdr/platform/intelligence/auto_lock_policy.hpp"
#include "sdr/platform/intelligence/decoder_arbitrator.hpp"
#include "sdr/platform/intelligence/decoder_registry.hpp"
#include "sdr/platform/intelligence/signal_classifier.hpp"
#include "sdr/platform/operations/operations_orchestrator.hpp"
#include "sdr/platform/timing/geo_timing_service.hpp"
#include "sdr/platform/timing/satellite_pass_service.hpp"
#include "sdr/platform/timing/transmission_history_store.hpp"
#include "sdr/platform/weather/weather_image_pipeline.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>

using namespace sdr::platform;

int main() {
    intelligence::DecoderRegistry registry;
    registry.register_default_decoders();
    intelligence::SignalClassifier classifier;
    intelligence::DecoderArbitrator arbitrator {registry};
    intelligence::AutoLockPolicy lock_policy;

    audio::VoiceRoutingService routing;
    routing.set_sinks({
        {"spk", "Speakers", audio::AudioSinkKind::speaker, true},
        {"rec", "Recorder", audio::AudioSinkKind::recording, true},
    });
    audio::VoiceOutputProfile profile {"ops", true, true, 1.5, true};

    integration::IntelligentSignalPipeline pipeline {classifier, arbitrator, lock_policy, routing};
    timing::GeoTimingService geo;
    timing::SatellitePassService sat;
    analysis::UnknownSignalWorkbench workbench;
    weather::WeatherImagePipeline weather_pipeline;
    operations::OperationsOrchestrator orchestrator {pipeline, geo, sat, workbench, weather_pipeline};

    const auto db_path = (std::filesystem::temp_directory_path() / "sdr_ops_orchestrator.sqlite").string();
    std::filesystem::remove(db_path);
    timing::TransmissionHistoryStore history {db_path};
    if (!history.is_open()) {
        std::cerr << "history store did not open\n";
        return EXIT_FAILURE;
    }

    operations::OperationsContext context;
    context.minute_of_day_utc = 370;
    context.day_of_year = 120;
    context.receiver_location = {51.5, -0.1, 25.0, "manual"};
    context.timed_targets.push_back({"NOAA APT", 137.1e6, 1.0, true});
    context.timed_targets.push_back({"Metro Voice", 162.55e6, 0.8, false});
    context.scan_windows.push_back({"Morning metro voice", 360, 420, 162.55e6, 1.3});
    context.weather_satellites.push_back({"NOAA-19", "APT", 137.1e6, 102.0, 98.0, true});

    operations::DetectionWorkItem detection;
    detection.snapshot.center_frequency_hz = 162.55e6;
    detection.snapshot.occupied_bandwidth_hz = 12500.0;
    detection.snapshot.snr_db = 8.0;
    detection.snapshot.dwell_ms = 900.0;
    detection.snapshot.occupancy_ratio = 0.8;
    detection.snapshot.framed = false;
    detection.snapshot.image_like = false;
    detection.snapshot.control_like = false;
    detection.snapshot.band_hint = "weather";
    context.detections.push_back(detection);

    operations::DetectionWorkItem unknown_detection;
    unknown_detection.snapshot.center_frequency_hz = 433.92e6;
    unknown_detection.snapshot.occupied_bandwidth_hz = 48000.0;
    unknown_detection.snapshot.snr_db = -2.0;
    unknown_detection.snapshot.dwell_ms = 120.0;
    unknown_detection.snapshot.symbol_rate_estimate = 16000.0;
    unknown_detection.snapshot.burst = true;
    unknown_detection.recovered_bits = {1,0,1,0,1,1,0,0,1,0,1,1,0,1,0,0,1,1,0,1,1,0,0,1,1,0,1,0,1,1,0,0};
    context.detections.push_back(unknown_detection);

    operations::WeatherCaptureRequest capture;
    capture.product_id = "NOAA19_370";
    capture.lines = {
        {0, {0, 40, 80, 120}},
        {1, {10, 50, 90, 130}},
        {2, {20, 60, 100, 140}},
    };
    context.weather_captures.push_back(capture);

    const auto plan = orchestrator.build_plan(context, profile, &history);

    if (plan.scheduled_targets.empty()) {
        std::cerr << "expected scheduled targets\n";
        return EXIT_FAILURE;
    }
    if (plan.predicted_passes.empty()) {
        std::cerr << "expected predicted passes\n";
        return EXIT_FAILURE;
    }
    if (plan.decode_actions.size() != 2U) {
        std::cerr << "expected two decode actions\n";
        return EXIT_FAILURE;
    }
    if (!plan.decode_actions[1].unknown_signal_report.has_value()) {
        std::cerr << "expected unknown signal workbench output\n";
        return EXIT_FAILURE;
    }
    if (plan.weather_products.empty() || plan.weather_products.front().width != 4) {
        std::cerr << "expected weather image product\n";
        return EXIT_FAILURE;
    }

    const auto persisted = history.build_profile(162.55e6, context.minute_of_day_utc);
    if (persisted.minutes_since_last_seen > 0) {
        std::cerr << "expected persisted history observation\n";
        return EXIT_FAILURE;
    }

    std::cout << "operations orchestrator ok\n";
    return EXIT_SUCCESS;
}
