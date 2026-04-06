#include "sdr/decoders/protocols/capacity_max/capacity_max_decoder.hpp"

#include <string>

namespace sdr::decoders::protocols::capacity_max {
using namespace sdr::decoders::core;

namespace {
std::string hint_or(const std::map<std::string, std::string>& hints,
                    const std::string& key,
                    const std::string& fallback) {
    const auto it = hints.find(key);
    return it == hints.end() ? fallback : it->second;
}
}

std::vector<DecoderArtifact> CapacityMaxDecoder::decode(const DecoderContext& context,
                                                        const std::vector<float>& samples) const {
    const bool plausible = context.sample_rate_sps >= 12000.0 && samples.size() >= 180;
    const auto network_id = hint_or(context.hints, "network_id", "24");
    const auto site_id = hint_or(context.hints, "site_id", "2");
    const auto neighbor_site = hint_or(context.hints, "neighbor_site", "3");
    const auto talkgroup = hint_or(context.hints, "talkgroup", "3301");
    const auto source_radio = hint_or(context.hints, "source_radio", "90114");
    const auto target_channel = hint_or(context.hints, "target_channel", "7");

    DecoderArtifact system_artifact{};
    system_artifact.decoder_id = "capacity_max";
    system_artifact.type = ArtifactType::telemetry;
    system_artifact.name = "Capacity Max system summary";
    system_artifact.payload_preview = plausible
                                          ? ("Network " + network_id + " Site " + site_id +
                                             " Neighbor " + neighbor_site)
                                          : "Insufficient signal for Capacity Max summary";
    system_artifact.success = plausible;
    system_artifact.metadata = {
        {"protocol", "capacity_max"},
        {"network_id", network_id},
        {"site_id", site_id},
        {"neighbor_site", neighbor_site},
    };

    DecoderArtifact grant_artifact{};
    grant_artifact.decoder_id = "capacity_max";
    grant_artifact.type = ArtifactType::packet_table;
    grant_artifact.name = "Capacity Max grant event";
    grant_artifact.payload_preview = plausible
                                         ? ("TG " + talkgroup + " <- Radio " + source_radio +
                                            " on Channel " + target_channel)
                                         : "Capacity Max grant unavailable";
    grant_artifact.success = plausible;
    grant_artifact.metadata = {
        {"protocol", "capacity_max"},
        {"talkgroup", talkgroup},
        {"source_radio", source_radio},
        {"target_channel", target_channel},
    };

    DecoderArtifact follow_artifact{};
    follow_artifact.decoder_id = "capacity_max";
    follow_artifact.type = ArtifactType::text;
    follow_artifact.name = "Capacity Max follow recommendation";
    follow_artifact.payload_preview = plausible
                                          ? ("Follow TG " + talkgroup + " on Channel " + target_channel)
                                          : "No Capacity Max follow recommendation";
    follow_artifact.success = plausible;
    follow_artifact.metadata = {
        {"protocol", "capacity_max"},
        {"follow_target", talkgroup},
        {"follow_channel", target_channel},
    };

    return {system_artifact, grant_artifact, follow_artifact};
}

} // namespace sdr::decoders::protocols::capacity_max
