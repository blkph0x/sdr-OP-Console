#pragma once

#include "sdr/dsp/fft/simple_fft.hpp"
#include "sdr/dsp/window/window_functions.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace sdr::dsp::spectrum {

struct SpectrumFrame {
    std::vector<float> power_db;
    double center_frequency_hz {0.0};
    double sample_rate_sps {0.0};
    double bin_width_hz {0.0};
    std::size_t fft_size {0};
    std::size_t peak_bin {0};
    std::size_t average_count {1};
    float mean_noise_floor_db {-120.0f};
    float median_noise_floor_db {-120.0f};

    [[nodiscard]] double bin_frequency_hz(std::size_t bin_index) const {
        const auto half_span = sample_rate_sps / 2.0;
        return center_frequency_hz - half_span + (static_cast<double>(bin_index) * bin_width_hz);
    }
};

class PsdEstimator {
public:
    [[nodiscard]] SpectrumFrame compute(
        std::span<const std::complex<float>> samples,
        double center_frequency_hz,
        double sample_rate_sps) const {
        if (samples.empty()) {
            throw std::invalid_argument("PSD requires non-empty sample input");
        }
        if ((samples.size() & (samples.size() - 1U)) != 0U) {
            throw std::invalid_argument("PSD requires power-of-two sample count");
        }

        auto window = sdr::dsp::window::WindowFunctions::hann(samples.size());
        std::vector<std::complex<float>> windowed(samples.size());
        for (std::size_t i = 0; i < samples.size(); ++i) {
            windowed[i] = samples[i] * window[i];
        }

        auto fft_bins = sdr::dsp::fft::SimpleFft::transformed_copy(windowed);

        SpectrumFrame frame;
        frame.center_frequency_hz = center_frequency_hz;
        frame.sample_rate_sps = sample_rate_sps;
        frame.fft_size = samples.size();
        frame.bin_width_hz = sample_rate_sps / static_cast<double>(samples.size());
        frame.power_db.resize(samples.size(), -std::numeric_limits<float>::infinity());

        float peak_value = -std::numeric_limits<float>::infinity();
        std::size_t peak_bin = 0;

        for (std::size_t i = 0; i < fft_bins.size(); ++i) {
            const auto shifted_index = (i + (fft_bins.size() / 2U)) % fft_bins.size();
            const auto power_linear = std::norm(fft_bins[i]) / static_cast<float>(fft_bins.size());
            const auto power_db = 10.0f * std::log10(std::max(power_linear, 1.0e-12f));
            frame.power_db[shifted_index] = power_db;

            if (power_db > peak_value) {
                peak_value = power_db;
                peak_bin = shifted_index;
            }
        }

        frame.peak_bin = peak_bin;
        return frame;
    }
};

} // namespace sdr::dsp::spectrum
