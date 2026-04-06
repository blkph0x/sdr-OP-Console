#include "sdr/decoders/core/decoder_types.hpp"

namespace sdr::decoders::core {

std::string to_string(ArtifactType type) {
    switch (type) {
        case ArtifactType::text: return "text";
        case ArtifactType::image: return "image";
        case ArtifactType::telemetry: return "telemetry";
        case ArtifactType::packet_table: return "packet_table";
        case ArtifactType::audio: return "audio";
        default: return "unknown";
    }
}

} // namespace sdr::decoders::core
