#pragma once

#include <algorithm>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace sdr::dsp::fft {

class SimpleFft {
public:
    static void transform(std::span<std::complex<float>> data) {
        const auto n = data.size();
        if (n == 0U || (n & (n - 1U)) != 0U) {
            throw std::invalid_argument("simple FFT requires a non-zero power-of-two input size");
        }

        std::size_t j = 0;
        for (std::size_t i = 1; i < n; ++i) {
            std::size_t bit = n >> 1U;
            while ((j & bit) != 0U) {
                j &= ~bit;
                bit >>= 1U;
            }
            j |= bit;
            if (i < j) {
                std::swap(data[i], data[j]);
            }
        }

        for (std::size_t len = 2; len <= n; len <<= 1U) {
            const auto angle = static_cast<float>(-2.0 * std::numbers::pi / static_cast<double>(len));
            const auto wlen = std::complex<float>(std::cos(angle), std::sin(angle));

            for (std::size_t i = 0; i < n; i += len) {
                auto w = std::complex<float>(1.0f, 0.0f);
                for (std::size_t j_inner = 0; j_inner < len / 2U; ++j_inner) {
                    const auto u = data[i + j_inner];
                    const auto v = data[i + j_inner + len / 2U] * w;
                    data[i + j_inner] = u + v;
                    data[i + j_inner + len / 2U] = u - v;
                    w *= wlen;
                }
            }
        }
    }

    static std::vector<std::complex<float>> transformed_copy(std::span<const std::complex<float>> data) {
        std::vector<std::complex<float>> copy(data.begin(), data.end());
        transform(copy);
        return copy;
    }
};

} // namespace sdr::dsp::fft
