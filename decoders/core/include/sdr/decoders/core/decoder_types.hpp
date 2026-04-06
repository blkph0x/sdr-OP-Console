#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::decoders::core {

enum class ArtifactType {
    text,
    image,
    telemetry,
    packet_table,
    audio,
    unknown,
};

struct DecoderContext {
    double center_frequency_hz{};
    double sample_rate_sps{};
    double snr_db{};
    std::map<std::string, std::string> hints;
};

struct DecoderArtifact {
    std::string decoder_id;
    ArtifactType type{ArtifactType::unknown};
    std::string name;
    std::string payload_preview;
    bool success{false};
    std::map<std::string, std::string> metadata;
};

class IDecoder {
public:
    virtual ~IDecoder() = default;
    virtual std::string_view id() const = 0;
    virtual std::vector<DecoderArtifact> decode(const DecoderContext& context,
                                                const std::vector<float>& samples) const = 0;
};

std::string to_string(ArtifactType type);

} // namespace sdr::decoders::core
