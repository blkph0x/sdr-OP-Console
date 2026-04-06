#include "sdr/dsp/convert/sample_format_converter.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using sdr::dsp::convert::SampleFormatConverter;

    std::vector<std::int16_t> int16_interleaved {32767, -32768, 0, 16384};
    std::vector<std::complex<float>> converted(2);
    SampleFormatConverter::int16_interleaved_to_complex_float(int16_interleaved, converted);

    if (std::abs(converted[0].real() - 0.9999695f) > 0.001f || std::abs(converted[0].imag() + 1.0f) > 0.001f) {
        std::cerr << "int16 conversion mismatch\n";
        return 1;
    }

    std::vector<std::uint8_t> u8_interleaved {255, 0, 128, 127};
    SampleFormatConverter::uint8_interleaved_to_complex_float(u8_interleaved, converted);
    if (std::abs(converted[0].real() - 0.99609375f) > 0.01f || std::abs(converted[0].imag() + 0.99609375f) > 0.01f) {
        std::cerr << "uint8 conversion mismatch\n";
        return 1;
    }

    std::vector<std::complex<std::int16_t>> packed {{16384, -16384}};
    const auto packed_converted = SampleFormatConverter::complex_int16_to_complex_float(packed);
    if (packed_converted.size() != 1 || std::abs(packed_converted[0].real() - 0.5f) > 0.01f) {
        std::cerr << "complex int16 conversion mismatch\n";
        return 1;
    }

    return 0;
}
