#pragma once

#include <algorithm>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sdr::dsp::convert {

class SampleFormatConverter {
public:
    static void int16_interleaved_to_complex_float(std::span<const std::int16_t> source, std::span<std::complex<float>> destination) {
        const auto complex_count = std::min(destination.size(), source.size() / 2U);
        constexpr float scale = 1.0f / 32768.0f;
        for (std::size_t i = 0; i < complex_count; ++i) {
            destination[i] = std::complex<float>(
                static_cast<float>(source[(2U * i)]) * scale,
                static_cast<float>(source[(2U * i) + 1U]) * scale);
        }
    }

    static void uint8_interleaved_to_complex_float(std::span<const std::uint8_t> source, std::span<std::complex<float>> destination) {
        const auto complex_count = std::min(destination.size(), source.size() / 2U);
        constexpr float scale = 1.0f / 128.0f;
        for (std::size_t i = 0; i < complex_count; ++i) {
            destination[i] = std::complex<float>(
                (static_cast<float>(source[(2U * i)]) - 127.5f) * scale,
                (static_cast<float>(source[(2U * i) + 1U]) - 127.5f) * scale);
        }
    }

    static std::vector<std::complex<float>> complex_int16_to_complex_float(std::span<const std::complex<std::int16_t>> source) {
        std::vector<std::complex<float>> converted(source.size());
        constexpr float scale = 1.0f / 32768.0f;
        for (std::size_t i = 0; i < source.size(); ++i) {
            converted[i] = std::complex<float>(
                static_cast<float>(source[i].real()) * scale,
                static_cast<float>(source[i].imag()) * scale);
        }
        return converted;
    }
};

} // namespace sdr::dsp::convert
