#include "sdr/platform/weather/weather_image_pipeline.hpp"

#include <algorithm>
#include <numeric>

namespace sdr::platform::weather {
WeatherImageProduct WeatherImagePipeline::assemble(const std::string& product_id,
                                                   const std::vector<ImageLine>& lines,
                                                   bool contrast_enhance) const {
    WeatherImageProduct product {};
    product.product_id = product_id;
    product.height = static_cast<int>(lines.size());
    for (const auto& line : lines) {
        product.width = std::max(product.width, static_cast<int>(line.pixels.size()));
    }
    product.pixels.assign(static_cast<std::size_t>(product.width * product.height), 0);

    for (const auto& line : lines) {
        for (std::size_t x = 0; x < line.pixels.size(); ++x) {
            product.pixels[static_cast<std::size_t>(line.line_number * product.width) + x] = line.pixels[x];
        }
    }

    if (contrast_enhance && !product.pixels.empty()) {
        const auto [minimum_it, maximum_it] = std::minmax_element(product.pixels.begin(), product.pixels.end());
        const int minimum = static_cast<int>(*minimum_it);
        const int maximum = static_cast<int>(*maximum_it);
        const int span = std::max(1, maximum - minimum);
        for (auto& pixel : product.pixels) {
            pixel = static_cast<std::uint8_t>(((static_cast<int>(pixel) - minimum) * 255) / span);
        }
        product.annotations.push_back("contrast-enhanced");
    }

    product.annotations.push_back("line-sync-recovered");
    product.annotations.push_back("pass-assembled");
    return product;
}

} // namespace sdr::platform::weather
