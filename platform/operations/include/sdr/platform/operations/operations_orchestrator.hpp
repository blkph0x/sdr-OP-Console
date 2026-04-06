#pragma once

#include "sdr/platform/analysis/unknown_signal_workbench.hpp"
#include "sdr/platform/audio/voice_routing_service.hpp"
#include "sdr/platform/integration/intelligent_signal_pipeline.hpp"
#include "sdr/platform/timing/geo_timing_service.hpp"
#include "sdr/platform/timing/satellite_pass_service.hpp"
#include "sdr/platform/timing/smart_scan_scheduler.hpp"
#include "sdr/platform/timing/transmission_history_store.hpp"
#include "sdr/platform/weather/weather_image_pipeline.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sdr::platform::operations {

struct DetectionWorkItem {
    integration::DetectionSnapshot snapshot {};
    std::optional<std::string> current_decoder_id {};
    double current_decoder_confidence {0.0};
    double seconds_since_last_success {1e6};
    std::vector<std::uint8_t> recovered_bits {};
    bool persist_history {true};
};

struct WeatherCaptureRequest {
    std::string product_id {};
    std::vector<weather::ImageLine> lines {};
    bool contrast_enhance {true};
};

struct OperationsContext {
    int minute_of_day_utc {0};
    int day_of_year {1};
    timing::ReceiverLocation receiver_location {};
    std::vector<timing::TimedTarget> timed_targets {};
    std::vector<timing::ScanWindow> scan_windows {};
    std::vector<timing::WeatherSatProfile> weather_satellites {};
    std::vector<DetectionWorkItem> detections {};
    std::vector<WeatherCaptureRequest> weather_captures {};
};

struct DecodeAction {
    integration::IntelligentDecodePlan plan {};
    std::optional<analysis::UnknownSignalReport> unknown_signal_report {};
    std::vector<std::string> notes {};
};

struct OperationsPlan {
    std::vector<timing::ScheduledTarget> scheduled_targets {};
    std::vector<timing::PredictedPassEvent> predicted_passes {};
    std::vector<DecodeAction> decode_actions {};
    std::vector<weather::WeatherImageProduct> weather_products {};
    std::vector<std::string> operator_notes {};
};

class OperationsOrchestrator {
public:
    OperationsOrchestrator(const integration::IntelligentSignalPipeline& signal_pipeline,
                           const timing::GeoTimingService& geo_timing_service,
                           const timing::SatellitePassService& satellite_pass_service,
                           const analysis::UnknownSignalWorkbench& unknown_signal_workbench,
                           const weather::WeatherImagePipeline& weather_image_pipeline);

    [[nodiscard]] OperationsPlan build_plan(const OperationsContext& context,
                                            const audio::VoiceOutputProfile& voice_profile,
                                            timing::TransmissionHistoryStore* history_store = nullptr) const;

private:
    const integration::IntelligentSignalPipeline& signal_pipeline_;
    const timing::GeoTimingService& geo_timing_service_;
    const timing::SatellitePassService& satellite_pass_service_;
    const analysis::UnknownSignalWorkbench& unknown_signal_workbench_;
    const weather::WeatherImagePipeline& weather_image_pipeline_;
};

} // namespace sdr::platform::operations
