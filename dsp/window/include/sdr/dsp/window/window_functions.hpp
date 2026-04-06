#pragma once

#include <cmath>
#include <numbers>
#include <vector>

namespace sdr::dsp::window {

class WindowFunctions {
public:
    static std::vector<float> hann(std::size_t size) {
        std::vector<float> values(size, 1.0f);
        if (size <= 1U) {
            return values;
        }

        for (std::size_t i = 0; i < size; ++i) {
            const auto ratio = static_cast<double>(i) / static_cast<double>(size - 1U);
            values[i] = static_cast<float>(0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * ratio));
        }
        return values;
    }
};

} // namespace sdr::dsp::window
