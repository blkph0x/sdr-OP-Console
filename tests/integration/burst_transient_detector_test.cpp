#include "sdr/detection/burst/burst_detector.hpp"
#include "sdr/detection/transient/transient_detector.hpp"

#include <iostream>
#include <vector>

int main() {
    sdr::dsp::spectrum::SpectrumFrame frame;
    frame.center_frequency_hz = 100e6;
    frame.sample_rate_sps = 2e6;
    frame.fft_size = 8;
    frame.mean_noise_floor_db = -50.0f;
    frame.power_db = {-52.0f, -51.0f, -20.0f, -18.0f, -19.0f, -53.0f, -52.0f, -51.0f};

    sdr::detection::burst::BurstDetector burst;
    const auto burst_result = burst.process(frame, {});
    if (burst_result.events.empty()) {
        std::cerr << "burst detector missed burst\n";
        return 1;
    }

    sdr::detection::transient::TransientDetector transient;
    sdr::dsp::spectrum::SpectrumFrame baseline = frame;
    baseline.power_db = std::vector<float>(8, -55.0f);
    (void) transient.process(baseline, {});
    const auto transient_result = transient.process(frame, {});
    if (transient_result.events.empty()) {
        std::cerr << "transient detector missed transient\n";
        return 1;
    }
    return 0;
}
