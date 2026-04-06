#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::detection::os_cfar {

struct OsCfarConfig {
    std::size_t training_cells {16};
    std::size_t guard_cells {2};
    std::size_t rank_index {8};
    float threshold_offset_db {7.0f};
    float min_snr_db {5.0f};
};

class OsCfarDetector final : public sdr::detection::core::IDetector {
public:
    explicit OsCfarDetector(OsCfarConfig config = {}) : config_(config) {
        if (config_.training_cells < 2U) {
            throw std::invalid_argument("OS-CFAR requires at least two training cells");
        }
    }

    [[nodiscard]] std::string_view id() const override { return "os-cfar"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        result.traces.push_back({std::string(id()), std::vector<float>(frame.power_db.size(), frame.median_noise_floor_db)});
        auto& thresholds = result.traces.back().threshold_db;

        const auto window = config_.training_cells + config_.guard_cells;
        if (frame.power_db.size() <= window * 2U) {
            return result;
        }

        std::vector<float> ordered_noise;
        ordered_noise.reserve(config_.training_cells * 2U);

        for (std::size_t cut = window; cut + window < frame.power_db.size(); ++cut) {
            ordered_noise.clear();
            for (std::size_t i = cut - window; i < cut - config_.guard_cells; ++i) {
                ordered_noise.push_back(frame.power_db[i]);
            }
            for (std::size_t i = cut + config_.guard_cells + 1U; i <= cut + window; ++i) {
                ordered_noise.push_back(frame.power_db[i]);
            }

            if (ordered_noise.empty()) {
                continue;
            }

            const auto rank = std::min<std::size_t>(config_.rank_index, ordered_noise.size() - 1U);
            std::nth_element(ordered_noise.begin(), ordered_noise.begin() + static_cast<std::ptrdiff_t>(rank), ordered_noise.end());
            const auto ordered_noise_db = ordered_noise[rank];
            const auto threshold_db = ordered_noise_db + config_.threshold_offset_db;
            thresholds[cut] = threshold_db;
            const auto snr_db = frame.power_db[cut] - ordered_noise_db;
            if (frame.power_db[cut] >= threshold_db && snr_db >= config_.min_snr_db) {
                result.events.push_back({
                    .detector_id = std::string(id()),
                    .bin_index = cut,
                    .absolute_frequency_hz = frame.bin_frequency_hz(cut),
                    .power_db = frame.power_db[cut],
                    .threshold_db = threshold_db,
                    .snr_db = snr_db,
                    .confidence = std::min(1.0f, std::max(0.05f, snr_db / 16.0f)),
                });
            }
        }

        return result;
    }

private:
    OsCfarConfig config_;
};

} // namespace sdr::detection::os_cfar
