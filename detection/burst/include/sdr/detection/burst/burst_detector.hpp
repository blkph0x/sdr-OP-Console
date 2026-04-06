#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <string_view>
#include <vector>

namespace sdr::detection::burst {

class BurstDetector final : public sdr::detection::core::IDetector {
public:
    [[nodiscard]] std::string_view id() const override { return "burst"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        std::vector<float> trace(frame.power_db.size(), frame.mean_noise_floor_db + 7.0f);
        result.traces.push_back({std::string(id()), trace});

        std::size_t run_start = 0;
        std::size_t run_length = 0;
        for (std::size_t i = 0; i < frame.power_db.size(); ++i) {
            const bool active = frame.power_db[i] >= trace[i];
            if (active) {
                if (run_length == 0U) {
                    run_start = i;
                }
                ++run_length;
            }
            if ((!active || i + 1U == frame.power_db.size()) && run_length > 0U) {
                if (run_length >= 3U) {
                    const auto peak_it = std::max_element(frame.power_db.begin() + static_cast<long long>(run_start), frame.power_db.begin() + static_cast<long long>(run_start + run_length));
                    const auto peak_index = static_cast<std::size_t>(std::distance(frame.power_db.begin(), peak_it));
                    const auto power_db = *peak_it;
                    sdr::detection::core::DetectionEvent event {};
                    event.detector_id = std::string(id());
                    event.bin_index = peak_index;
                    event.absolute_frequency_hz = frame.bin_frequency_hz(peak_index);
                    event.power_db = power_db;
                    event.threshold_db = trace[peak_index];
                    event.snr_db = power_db - frame.mean_noise_floor_db;
                    event.confidence = std::min(1.0f, (power_db - frame.mean_noise_floor_db) / 20.0f);
                    result.events.push_back(event);
                }
                run_length = 0U;
            }
        }
        return result;
    }
};

} // namespace sdr::detection::burst
