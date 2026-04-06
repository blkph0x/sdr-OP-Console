#include "sdr/dsp/spectrum/psd_estimator.hpp"

#include <cassert>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

int main() {
    constexpr std::size_t fft_size = 1024;
    constexpr double sample_rate_sps = 1'024'000.0;
    constexpr double center_frequency_hz = 100'000'000.0;
    constexpr double tone_offset_hz = 128'000.0;

    std::vector<std::complex<float>> samples(fft_size);
    double phase = 0.0;
    const double phase_step = 2.0 * std::numbers::pi * tone_offset_hz / sample_rate_sps;

    for (auto& sample : samples) {
        sample = std::complex<float>(
            static_cast<float>(std::cos(phase)),
            static_cast<float>(std::sin(phase)));
        phase += phase_step;
    }

    sdr::dsp::spectrum::PsdEstimator estimator;
    const auto frame = estimator.compute(samples, center_frequency_hz, sample_rate_sps);
    const auto peak_frequency_hz = frame.bin_frequency_hz(frame.peak_bin);

    assert(frame.fft_size == fft_size);
    assert(std::abs(peak_frequency_hz - (center_frequency_hz + tone_offset_hz)) <= frame.bin_width_hz * 2.0);

    return 0;
}
