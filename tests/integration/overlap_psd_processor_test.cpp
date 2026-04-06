#include "sdr/dsp/spectrum/overlap_psd_processor.hpp"

#include <cassert>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

int main() {
    constexpr double sample_rate_sps = 1'024'000.0;
    constexpr double center_frequency_hz = 100'000'000.0;
    constexpr double tone_offset_hz = 128'000.0;
    constexpr std::size_t fft_size = 1024;

    std::vector<std::complex<float>> samples(fft_size * 4U);
    double phase = 0.0;
    const double phase_step = 2.0 * std::numbers::pi * tone_offset_hz / sample_rate_sps;
    for (auto& sample : samples) {
        sample = {static_cast<float>(std::cos(phase)), static_cast<float>(std::sin(phase))};
        phase += phase_step;
    }

    sdr::dsp::spectrum::OverlapPsdProcessor processor({.fft_size = fft_size, .hop_size = fft_size / 2U, .average_count = 2U});
    const auto frames = processor.process(samples, center_frequency_hz, sample_rate_sps);

    assert(!frames.empty());
    const auto& frame = frames.front();
    const auto peak_frequency_hz = frame.bin_frequency_hz(frame.peak_bin);
    assert(frame.average_count == 2U);
    assert(std::abs(peak_frequency_hz - (center_frequency_hz + tone_offset_hz)) <= frame.bin_width_hz * 2.0);
    assert(frame.median_noise_floor_db < frame.power_db[frame.peak_bin]);
    return 0;
}
