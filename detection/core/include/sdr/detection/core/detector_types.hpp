#pragma once

#include "sdr/dsp/spectrum/psd_estimator.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdr::detection::core {

struct DetectorContext {
    std::uint64_t frame_index {0};
    double center_frequency_hz {0.0};
    double sample_rate_sps {0.0};
};

struct ThresholdTrace {
    std::string detector_id;
    std::vector<float> threshold_db;
};

struct DetectionEvent {
    std::string detector_id;
    std::size_t bin_index {0};
    double absolute_frequency_hz {0.0};
    float power_db {0.0f};
    float threshold_db {0.0f};
    float snr_db {0.0f};
    float confidence {0.0f};
};

struct DetectionResult {
    std::vector<DetectionEvent> events;
    std::vector<ThresholdTrace> traces;
};

class IDetector {
public:
    virtual ~IDetector() = default;
    [[nodiscard]] virtual std::string_view id() const = 0;
    [[nodiscard]] virtual DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const DetectorContext& context) = 0;
};

} // namespace sdr::detection::core
