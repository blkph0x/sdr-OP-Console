#pragma once
#include "sdr/decoders/core/decoder_registry.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sdr::decoders::core {

struct RuntimeDecodeResult {
    DecodePlan plan;
    std::vector<DecoderArtifact> artifacts;
};

struct DecoderArtifactSummary {
    std::string decoder_id;
    std::string artifact_type;
    std::string name;
    std::string payload_preview;
    bool success{false};
};

[[nodiscard]] std::shared_ptr<DecoderRegistry> make_default_decoder_registry();
[[nodiscard]] RuntimeDecodeResult run_live_decode_pipeline(const DecoderContext& context,
                                                           const std::vector<float>& samples,
                                                           const DecoderRegistry& registry);
[[nodiscard]] RuntimeDecodeResult run_replay_decode_pipeline(const DecoderContext& context,
                                                             const std::vector<float>& samples,
                                                             const DecoderRegistry& registry);
[[nodiscard]] std::vector<DecoderArtifactSummary> summarize_artifacts(
    const std::vector<DecoderArtifact>& artifacts,
    std::size_t max_preview_length = 96);

} // namespace sdr::decoders::core
