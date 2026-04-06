#include "sdr/decoders/protocols/p25/p25_decoder.hpp"

#include <string>

namespace sdr::decoders::protocols::p25 {
using namespace sdr::decoders::core;

namespace {
std::string hint_or(const std::map<std::string, std::string>& hints,
                    const std::string& key,
                    const std::string& fallback) {
    const auto it = hints.find(key);
    return it == hints.end() ? fallback : it->second;
}
}

std::vector<DecoderArtifact> P25Decoder::decode(const DecoderContext& context,
                                                const std::vector<float>& samples) const {
    const bool plausible = context.sample_rate_sps >= 9600.0 && samples.size() >= 180;
    const auto system_id = hint_or(context.hints, "system_id", "001");
    const auto site_id = hint_or(context.hints, "site_id", "1");
    const auto nac = hint_or(context.hints, "nac", "293");
    const auto talkgroup = hint_or(context.hints, "talkgroup", "101");
    const auto source_unit = hint_or(context.hints, "source_unit", "2001");
    const auto channel = hint_or(context.hints, "channel", "851.012500");
    const auto event_kind = hint_or(context.hints, "event_kind", "group_voice_grant");

    DecoderArtifact system_artifact{};
    system_artifact.decoder_id = "p25";
    system_artifact.type = ArtifactType::telemetry;
    system_artifact.name = "P25 system summary";
    system_artifact.payload_preview =
        plausible ? ("System " + system_id + " Site " + site_id + " NAC " + nac)
                  : "Insufficient symbol stream for P25 control summary";
    system_artifact.success = plausible;
    system_artifact.metadata = {
        {"protocol", "p25"},
        {"system_id", system_id},
        {"site_id", site_id},
        {"nac", nac},
    };

    DecoderArtifact grant_artifact{};
    grant_artifact.decoder_id = "p25";
    grant_artifact.type = ArtifactType::packet_table;
    grant_artifact.name = "P25 grant event";
    grant_artifact.payload_preview = plausible
                                         ? ("TG " + talkgroup + " <- Unit " + source_unit +
                                            " on " + channel + " MHz")
                                         : "P25 grant event unavailable";
    grant_artifact.success = plausible;
    grant_artifact.metadata = {
        {"protocol", "p25"},
        {"event_kind", event_kind},
        {"talkgroup", talkgroup},
        {"source_unit", source_unit},
        {"channel", channel},
    };

    DecoderArtifact follow_artifact{};
    follow_artifact.decoder_id = "p25";
    follow_artifact.type = ArtifactType::text;
    follow_artifact.name = "P25 follow recommendation";
    follow_artifact.payload_preview = plausible ? ("Follow TG " + talkgroup + " on " + channel + " MHz")
                                                : "No follow recommendation";
    follow_artifact.success = plausible;
    follow_artifact.metadata = {
        {"protocol", "p25"},
        {"follow_target", talkgroup},
        {"follow_frequency_mhz", channel},
    };

    return {system_artifact, grant_artifact, follow_artifact};
}

} // namespace sdr::decoders::protocols::p25
