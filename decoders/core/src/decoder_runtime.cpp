#include "sdr/decoders/core/decoder_runtime.hpp"

#include "sdr/decoders/image/sstv/sstv_decoder.hpp"
#include "sdr/decoders/image/weather_apt/weather_apt_decoder.hpp"
#include "sdr/decoders/protocols/aprs/aprs_decoder.hpp"
#include "sdr/decoders/protocols/p25/p25_decoder.hpp"
#include "sdr/decoders/protocols/connect_plus/connect_plus_decoder.hpp"
#include "sdr/decoders/protocols/capacity_max/capacity_max_decoder.hpp"

#include <algorithm>

namespace sdr::decoders::core {

std::shared_ptr<DecoderRegistry> make_default_decoder_registry() {
    auto registry = std::make_shared<DecoderRegistry>();
    registry->register_decoder(std::make_shared<sdr::decoders::image::sstv::SstvDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::image::weather_apt::WeatherAptDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::aprs::AprsDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::p25::P25Decoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::connect_plus::ConnectPlusDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::capacity_max::CapacityMaxDecoder>());
    return registry;
}

namespace {
RuntimeDecodeResult run_pipeline(const DecoderContext& context,
                                 const std::vector<float>& samples,
                                 const DecoderRegistry& registry,
                                 const bool replay_mode) {
    RuntimeDecodeResult result{};
    result.plan = build_decode_plan(context);
    for (const auto& decoder_id : result.plan.decoder_ids) {
        auto decoder = registry.find(decoder_id);
        if (!decoder) {
            continue;
        }
        auto decoded = decoder->decode(context, samples);
        for (auto& artifact : decoded) {
            artifact.metadata["runtime_mode"] = replay_mode ? "replay" : "live";
        }
        result.artifacts.insert(result.artifacts.end(), decoded.begin(), decoded.end());
    }
    return result;
}
} // namespace

RuntimeDecodeResult run_live_decode_pipeline(const DecoderContext& context,
                                             const std::vector<float>& samples,
                                             const DecoderRegistry& registry) {
    return run_pipeline(context, samples, registry, false);
}

RuntimeDecodeResult run_replay_decode_pipeline(const DecoderContext& context,
                                               const std::vector<float>& samples,
                                               const DecoderRegistry& registry) {
    return run_pipeline(context, samples, registry, true);
}

std::vector<DecoderArtifactSummary> summarize_artifacts(const std::vector<DecoderArtifact>& artifacts,
                                                        const std::size_t max_preview_length) {
    std::vector<DecoderArtifactSummary> summaries;
    summaries.reserve(artifacts.size());
    for (const auto& artifact : artifacts) {
        DecoderArtifactSummary summary{};
        summary.decoder_id = artifact.decoder_id;
        summary.artifact_type = to_string(artifact.type);
        summary.name = artifact.name;
        summary.success = artifact.success;
        summary.payload_preview = artifact.payload_preview.size() > max_preview_length
                                      ? artifact.payload_preview.substr(0, max_preview_length)
                                      : artifact.payload_preview;
        summaries.push_back(std::move(summary));
    }
    return summaries;
}

} // namespace sdr::decoders::core
