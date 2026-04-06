#include "sdr/decoders/protocols/aprs/aprs_decoder.hpp"

#include <string>
#include <vector>

namespace sdr::decoders::protocols::aprs {
using namespace sdr::decoders::core;

namespace {
std::string metadata_value(const std::map<std::string, std::string>& values,
                           const std::string& key,
                           const std::string& fallback) {
    const auto it = values.find(key);
    return it == values.end() ? fallback : it->second;
}

struct ParsedAprsFrame {
    std::string source{"N0CALL"};
    std::string destination{"APRS"};
    std::string path;
    std::string info{">Position/telemetry preview"};
    bool valid{false};
};

ParsedAprsFrame parse_frame(const std::string& frame) {
    ParsedAprsFrame parsed{};
    const auto gt = frame.find('>');
    const auto colon = frame.find(':');
    if (gt == std::string::npos || colon == std::string::npos || gt == 0 || colon <= gt + 1) {
        return parsed;
    }
    parsed.source = frame.substr(0, gt);
    const std::string route = frame.substr(gt + 1, colon - gt - 1);
    const auto comma = route.find(',');
    parsed.destination = comma == std::string::npos ? route : route.substr(0, comma);
    parsed.path = comma == std::string::npos ? std::string{} : route.substr(comma + 1);
    parsed.info = frame.substr(colon + 1);
    parsed.valid = true;
    return parsed;
}

bool looks_like_position(const std::string& info) {
    return !info.empty() && (info[0] == '!' || info[0] == '=' || info[0] == '/' || info[0] == '@');
}
} // namespace

std::vector<DecoderArtifact> AprsDecoder::decode(const DecoderContext& context,
                                                 const std::vector<float>& samples) const {
    const bool plausible = context.sample_rate_sps >= 8000.0 && samples.size() >= 128;
    const std::string frame = metadata_value(context.hints, "frame", std::string{});
    ParsedAprsFrame parsed = parse_frame(frame);
    if (!parsed.valid) {
        parsed.source = metadata_value(context.hints, "source", "N0CALL");
        parsed.info = metadata_value(context.hints, "message", ">Position/telemetry preview");
    }

    DecoderArtifact packet_artifact{};
    packet_artifact.decoder_id = "aprs";
    packet_artifact.type = ArtifactType::packet_table;
    packet_artifact.name = "APRS packet summary";
    packet_artifact.payload_preview = plausible ? (parsed.source + ">" + parsed.destination + ": " + parsed.info)
                                                : "Insufficient AFSK-like samples for APRS preview";
    packet_artifact.success = plausible;
    packet_artifact.metadata = {
        {"source", parsed.source},
        {"destination", parsed.destination},
        {"path", parsed.path},
        {"frame_kind", looks_like_position(parsed.info) ? "position" : "message"},
    };

    DecoderArtifact text_artifact{};
    text_artifact.decoder_id = "aprs";
    text_artifact.type = ArtifactType::text;
    text_artifact.name = "APRS message extraction";
    text_artifact.payload_preview = parsed.info;
    text_artifact.success = plausible;
    text_artifact.metadata = {
        {"source", parsed.source},
        {"info_length", std::to_string(parsed.info.size())},
    };

    std::vector<DecoderArtifact> artifacts{packet_artifact, text_artifact};
    if (looks_like_position(parsed.info)) {
        DecoderArtifact telemetry_artifact{};
        telemetry_artifact.decoder_id = "aprs";
        telemetry_artifact.type = ArtifactType::telemetry;
        telemetry_artifact.name = "APRS position candidate";
        telemetry_artifact.payload_preview = "Position-like payload detected";
        telemetry_artifact.success = plausible;
        telemetry_artifact.metadata = {
            {"source", parsed.source},
            {"position_candidate", "true"},
        };
        artifacts.push_back(telemetry_artifact);
    }

    return artifacts;
}

} // namespace sdr::decoders::protocols::aprs
