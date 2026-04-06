#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sdr::platform::weather {

struct ImageLine {
    int line_number {0};
    std::vector<std::uint8_t> pixels {};
};

struct WeatherImageProduct {
    std::string product_id {};
    int width {0};
    int height {0};
    std::vector<std::uint8_t> pixels {};
    std::vector<std::string> annotations {};
};

class WeatherImagePipeline {
public:
    [[nodiscard]] WeatherImageProduct assemble(const std::string& product_id,
                                               const std::vector<ImageLine>& lines,
                                               bool contrast_enhance) const;
};

} // namespace sdr::platform::weather
