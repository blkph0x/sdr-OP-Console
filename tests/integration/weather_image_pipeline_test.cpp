#include "sdr/platform/weather/weather_image_pipeline.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform::weather;

int main() {
    WeatherImagePipeline pipeline;
    const WeatherImageProduct product = pipeline.assemble(
        "noaa-pass-001",
        {
            {0, {10, 20, 30, 40}},
            {1, {15, 25, 35, 45}},
            {2, {20, 30, 40, 50}},
        },
        true);

    if (product.width != 4 || product.height != 3 || product.pixels.size() != 12) {
        std::cerr << "Unexpected image dimensions\n";
        return EXIT_FAILURE;
    }
    if (product.annotations.empty()) {
        std::cerr << "Expected annotations\n";
        return EXIT_FAILURE;
    }

    std::cout << "weather image pipeline ok\n";
    return EXIT_SUCCESS;
}
