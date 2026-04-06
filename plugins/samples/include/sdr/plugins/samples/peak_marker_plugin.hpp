#pragma once

#include "sdr/plugins/sdk/plugin_api.hpp"

#include <algorithm>
#include <memory>
#include <string_view>

namespace sdr::plugins::samples {

class PeakMarkerDetector final : public sdr::detection::core::IDetector {
public:
    [[nodiscard]] std::string_view id() const override { return "sample.peak_marker"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        if (frame.power_db.empty()) {
            return result;
        }
        const auto iterator = std::max_element(frame.power_db.begin(), frame.power_db.end());
        const auto index = static_cast<std::size_t>(std::distance(frame.power_db.begin(), iterator));
        sdr::detection::core::DetectionEvent event;
        event.detector_id = std::string(id());
        event.bin_index = index;
        event.absolute_frequency_hz = frame.bin_frequency_hz(index);
        event.power_db = *iterator;
        event.threshold_db = frame.mean_noise_floor_db;
        event.snr_db = *iterator - frame.mean_noise_floor_db;
        event.confidence = 0.55f;
        result.events.push_back(std::move(event));
        return result;
    }
};

class PeakMarkerPlugin final : public sdr::plugins::sdk::IDetectorPlugin {
public:
    PeakMarkerPlugin() {
        descriptor_.id = "sample.peak_marker";
        descriptor_.display_name = "Peak Marker Sample Plugin";
        descriptor_.vendor = "OpenAI Sample";
        descriptor_.version = "0.1.0";
        descriptor_.capabilities = {sdr::plugins::sdk::PluginCapability::detector};
    }

    [[nodiscard]] const sdr::plugins::sdk::PluginDescriptor& descriptor() const noexcept override { return descriptor_; }

    [[nodiscard]] sdr::plugins::sdk::DetectorFactory create_detector_factory() const override {
        return [] { return std::make_unique<PeakMarkerDetector>(); };
    }

private:
    sdr::plugins::sdk::PluginDescriptor descriptor_;
};

} // namespace sdr::plugins::samples
