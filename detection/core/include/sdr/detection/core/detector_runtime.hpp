#pragma once

#include "sdr/detection/core/detector_types.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace sdr::detection::core {

class DetectorRuntime {
public:
    explicit DetectorRuntime(sdr::platform::telemetry::TelemetryBus* telemetry_bus = nullptr)
        : telemetry_bus_(telemetry_bus) {}

    void add_detector(std::unique_ptr<IDetector> detector) {
        detectors_.push_back(std::move(detector));
    }

    [[nodiscard]] DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const DetectorContext& context) {
        DetectionResult merged;
        for (auto& detector : detectors_) {
            auto result = detector->process(frame, context);
            merged.traces.insert(merged.traces.end(), result.traces.begin(), result.traces.end());
            merged.events.insert(merged.events.end(), result.events.begin(), result.events.end());
        }

        std::sort(merged.events.begin(), merged.events.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.bin_index != rhs.bin_index) {
                return lhs.bin_index < rhs.bin_index;
            }
            return lhs.confidence > rhs.confidence;
        });

        std::vector<DetectionEvent> deduplicated;
        for (const auto& event : merged.events) {
            if (!deduplicated.empty()) {
                auto& previous = deduplicated.back();
                if (std::abs(static_cast<long long>(event.bin_index) - static_cast<long long>(previous.bin_index)) <= 1LL) {
                    if (event.confidence > previous.confidence) {
                        previous = event;
                    }
                    continue;
                }
            }
            deduplicated.push_back(event);
        }
        merged.events = std::move(deduplicated);

        if (telemetry_bus_ != nullptr) {
            telemetry_bus_->publish(
                "detection.runtime.frame",
                "detector-runtime",
                "processed spectrum frame with " + std::to_string(merged.events.size()) + " merged events");
        }
        return merged;
    }

    [[nodiscard]] std::vector<std::unique_ptr<IDetector>> release_detectors() {
        return std::move(detectors_);
    }

private:
    std::vector<std::unique_ptr<IDetector>> detectors_;
    sdr::platform::telemetry::TelemetryBus* telemetry_bus_ {nullptr};
};

} // namespace sdr::detection::core
