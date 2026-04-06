#include "sdr/decoders/image/weather_apt/weather_apt_decoder.hpp"

#include <algorithm>
#include <sstream>

namespace sdr::decoders::image::weather_apt {
using namespace sdr::decoders::core;

namespace {
std::string metadata_value(const std::map<std::string, std::string>& values,
                           const std::string& key,
                           const std::string& fallback) {
    const auto it = values.find(key);
    return it == values.end() ? fallback : it->second;
}

std::string build_line_preview(const std::vector<float>& samples, const std::size_t width) {
    static constexpr char kRamp[] = " .:-=+*#%@";
    std::ostringstream oss;
    for (std::size_t i = 0; i < width; ++i) {
        const float normalized = std::clamp((samples[i % samples.size()] + 1.0F) * 0.5F, 0.0F, 1.0F);
        const std::size_t ramp_index = static_cast<std::size_t>(normalized * 9.0F);
        oss << kRamp[std::min<std::size_t>(ramp_index, 9)];
    }
    return oss.str();
}
} // namespace

std::vector<DecoderArtifact> WeatherAptDecoder::decode(const DecoderContext& context,
                                                       const std::vector<float>& samples) const {
    const bool plausible = context.sample_rate_sps >= 20000.0 && samples.size() >= 512;
    const std::string satellite = metadata_value(context.hints, "satellite", "NOAA candidate");
    if (!plausible) {
        return {{
            .decoder_id = "weather_apt",
            .type = ArtifactType::image,
            .name = "APT weather image candidate",
            .payload_preview = "Insufficient APT-like bandwidth/samples",
            .success = false,
            .metadata = {{"satellite", satellite}},
        }};
    }

    constexpr std::size_t line_width = 32;
    constexpr std::size_t line_count = 6;
    std::ostringstream image_preview;
    const std::size_t chunk = samples.size() / line_count;
    for (std::size_t line = 0; line < line_count; ++line) {
        const auto begin = samples.begin() + static_cast<long>(line * chunk);
        const auto end = (line + 1 == line_count) ? samples.end() : begin + static_cast<long>(chunk);
        const std::vector<float> line_samples(begin, end);
        image_preview << build_line_preview(line_samples, line_width);
        if (line + 1 != line_count) {
            image_preview << "\n";
        }
    }

    DecoderArtifact image_artifact{};
    image_artifact.decoder_id = "weather_apt";
    image_artifact.type = ArtifactType::image;
    image_artifact.name = "APT image line assembly";
    image_artifact.payload_preview = image_preview.str();
    image_artifact.success = true;
    image_artifact.metadata = {
        {"satellite", satellite},
        {"line_count", std::to_string(line_count)},
        {"line_width", std::to_string(line_width)},
        {"product", "grayscale_preview"},
    };

    DecoderArtifact telemetry_artifact{};
    telemetry_artifact.decoder_id = "weather_apt";
    telemetry_artifact.type = ArtifactType::telemetry;
    telemetry_artifact.name = "APT telemetry summary";
    telemetry_artifact.payload_preview = "Satellite=" + satellite + ", channel A/B preview assembled";
    telemetry_artifact.success = true;
    telemetry_artifact.metadata = {
        {"channel_a", "preview"},
        {"channel_b", "preview"},
        {"sample_rate_sps", std::to_string(static_cast<int>(context.sample_rate_sps))},
    };

    return {image_artifact, telemetry_artifact};
}

} // namespace sdr::decoders::image::weather_apt
