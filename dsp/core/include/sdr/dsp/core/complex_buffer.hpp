#pragma once

#include <complex>
#include <cstddef>
#include <span>
#include <vector>

namespace sdr::dsp::core {

class ComplexBuffer {
public:
    explicit ComplexBuffer(std::size_t sample_count)
        : samples_(sample_count) {}

    [[nodiscard]] std::span<std::complex<float>> span() noexcept { return samples_; }
    [[nodiscard]] std::span<const std::complex<float>> span() const noexcept { return samples_; }
    [[nodiscard]] std::size_t size() const noexcept { return samples_.size(); }

private:
    std::vector<std::complex<float>> samples_;
};

} // namespace sdr::dsp::core
