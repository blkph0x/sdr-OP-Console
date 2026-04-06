#include "sdr/detection/os_cfar/os_cfar_detector.hpp"
#include "sdr/dsp/spectrum/psd_estimator.hpp"

#include <cassert>
#include <complex>
#include <vector>

int main() {
    sdr::dsp::spectrum::SpectrumFrame frame;
    frame.center_frequency_hz = 100'000'000.0;
    frame.sample_rate_sps = 1'024'000.0;
    frame.fft_size = 16;
    frame.bin_width_hz = frame.sample_rate_sps / static_cast<double>(frame.fft_size);
    frame.median_noise_floor_db = -90.0f;
    frame.power_db.assign(16, -90.0f);
    frame.power_db[9] = -60.0f;

    sdr::detection::os_cfar::OsCfarDetector detector({.training_cells = 4, .guard_cells = 1, .rank_index = 3, .threshold_offset_db = 8.0f, .min_snr_db = 10.0f});
    auto result = detector.process(frame, {});
    assert(!result.events.empty());
    assert(result.events.front().bin_index == 9);
    return 0;
}
