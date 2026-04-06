#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace sdr::detection::transient {

class TransientDetector final : public sdr::detection::core::IDetector {
public:
    [[nodiscard]] std::string_view id() const override { return "transient"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        std::vector<float> trace(frame.power_db.size(), frame.mean_noise_floor_db + 10.0f);
        result.traces.push_back({std::string(id()), trace});
        if (previous_power_.size() != frame.power_db.size()) {
            previous_power_ = frame.power_db;
            return result;
        }

        for (std::size_t i = 0; i < frame.power_db.size(); ++i) {
            const auto delta = frame.power_db[i] - previous_power_[i];
            if (frame.power_db[i] >= trace[i] && delta >= 6.0f) {
                sdr::detection::core::DetectionEvent event {};
                event.detector_id = std::string(id());
                event.bin_index = i;
                event.absolute_frequency_hz = frame.bin_frequency_hz(i);
                event.power_db = frame.power_db[i];
                event.threshold_db = trace[i];
                event.snr_db = frame.power_db[i] - frame.mean_noise_floor_db;
                event.confidence = std::min(1.0f, delta / 12.0f);
                result.events.push_back(event);
            }
        }
        previous_power_ = frame.power_db;
        return result;
    }

private:
    std::vector<float> previous_power_;
};

} // namespace sdr::detection::transient
