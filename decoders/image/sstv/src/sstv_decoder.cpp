#include "sdr/decoders/image/sstv/sstv_decoder.hpp"

#include <algorithm>
#include <sstream>

namespace sdr::decoders::image::sstv {
using namespace sdr::decoders::core;

namespace {
std::string metadata_value(const std::map<std::string, std::string>& values,
                           const std::string& key,
                           const std::string& fallback) {
    const auto it = values.find(key);
    return it == values.end() ? fallback : it->second;
}

std::string build_preview_grid(const std::vector<float>& samples,
                               const std::size_t width,
                               const std::size_t height) {
    static constexpr char kRamp[] = " .:-=+*#%@";
    std::ostringstream oss;
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const std::size_t index = (y * width + x) % samples.size();
            const float normalized = std::clamp((samples[index] + 1.0F) * 0.5F, 0.0F, 1.0F);
            const std::size_t ramp_index = static_cast<std::size_t>(normalized * 9.0F);
            oss << kRamp[std::min<std::size_t>(ramp_index, 9)];
        }
        if (y + 1 != height) {
            oss << "\n";
        }
    }
    return oss.str();
}
} // namespace

std::vector<DecoderArtifact> SstvDecoder::decode(const DecoderContext& context,
                                                 const std::vector<float>& samples) const {
    const std::string mode = metadata_value(context.hints, "sstv_mode", "Scottie/Martin candidate");
    const bool plausible = context.sample_rate_sps >= 8000.0 && samples.size() >= 256;
    if (!plausible) {
        return {{
            .decoder_id = "sstv",
            .type = ArtifactType::image,
            .name = "SSTV image candidate",
            .payload_preview = "Insufficient audio-like samples for SSTV preview",
            .success = false,
            .metadata = {{"mode", mode}},
        }};
    }

    constexpr std::size_t preview_width = 16;
    constexpr std::size_t preview_height = 8;
    const auto preview = build_preview_grid(samples, preview_width, preview_height);

    DecoderArtifact image_artifact{};
    image_artifact.decoder_id = "sstv";
    image_artifact.type = ArtifactType::image;
    image_artifact.name = "SSTV image preview";
    image_artifact.payload_preview = preview;
    image_artifact.success = true;
    image_artifact.metadata = {
        {"mode", mode},
        {"width", std::to_string(preview_width)},
        {"height", std::to_string(preview_height)},
        {"preview_kind", "ascii_grayscale"},
    };

    DecoderArtifact summary_artifact{};
    summary_artifact.decoder_id = "sstv";
    summary_artifact.type = ArtifactType::text;
    summary_artifact.name = "SSTV decode summary";
    summary_artifact.payload_preview = "Mode=" + mode + ", preview lines synthesized";
    summary_artifact.success = true;
    summary_artifact.metadata = {
        {"line_count", std::to_string(preview_height)},
        {"sample_rate_sps", std::to_string(static_cast<int>(context.sample_rate_sps))},
    };

    return {image_artifact, summary_artifact};
}

} // namespace sdr::decoders::image::sstv
