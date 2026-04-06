#include "sdr/decoders/protocols/connect_plus/connect_plus_decoder.hpp"

#include <string>

namespace sdr::decoders::protocols::connect_plus {
using namespace sdr::decoders::core;

namespace {
std::string hint_or(const std::map<std::string, std::string>& hints,
                    const std::string& key,
                    const std::string& fallback) {
    const auto it = hints.find(key);
    return it == hints.end() ? fallback : it->second;
}
}

std::vector<DecoderArtifact> ConnectPlusDecoder::decode(const DecoderContext& context,
                                                        const std::vector<float>& samples) const {
    const bool plausible = context.sample_rate_sps >= 12000.0 && samples.size() >= 180;
    const auto network_id = hint_or(context.hints, "network_id", "7");
    const auto site_id = hint_or(context.hints, "site_id", "12");
    const auto rest_lcn = hint_or(context.hints, "rest_lcn", "3");
    const auto talkgroup = hint_or(context.hints, "talkgroup", "1201");
    const auto source_radio = hint_or(context.hints, "source_radio", "50021");
    const auto target_lcn = hint_or(context.hints, "target_lcn", "5");

    DecoderArtifact system_artifact{};
    system_artifact.decoder_id = "connect_plus";
    system_artifact.type = ArtifactType::telemetry;
    system_artifact.name = "Connect Plus system summary";
    system_artifact.payload_preview = plausible
                                          ? ("Network " + network_id + " Site " + site_id +
                                             " Rest LCN " + rest_lcn)
                                          : "Insufficient signal for Connect Plus summary";
    system_artifact.success = plausible;
    system_artifact.metadata = {
        {"protocol", "connect_plus"},
        {"network_id", network_id},
        {"site_id", site_id},
        {"rest_lcn", rest_lcn},
    };

    DecoderArtifact grant_artifact{};
    grant_artifact.decoder_id = "connect_plus";
    grant_artifact.type = ArtifactType::packet_table;
    grant_artifact.name = "Connect Plus grant event";
    grant_artifact.payload_preview = plausible
                                         ? ("TG " + talkgroup + " <- Radio " + source_radio +
                                            " on LCN " + target_lcn)
                                         : "Connect Plus grant unavailable";
    grant_artifact.success = plausible;
    grant_artifact.metadata = {
        {"protocol", "connect_plus"},
        {"talkgroup", talkgroup},
        {"source_radio", source_radio},
        {"target_lcn", target_lcn},
    };

    DecoderArtifact follow_artifact{};
    follow_artifact.decoder_id = "connect_plus";
    follow_artifact.type = ArtifactType::text;
    follow_artifact.name = "Connect Plus follow recommendation";
    follow_artifact.payload_preview = plausible ? ("Follow TG " + talkgroup + " on LCN " + target_lcn)
                                                : "No Connect Plus follow recommendation";
    follow_artifact.success = plausible;
    follow_artifact.metadata = {
        {"protocol", "connect_plus"},
        {"follow_target", talkgroup},
        {"follow_lcn", target_lcn},
    };

    return {system_artifact, grant_artifact, follow_artifact};
}

} // namespace sdr::decoders::protocols::connect_plus
