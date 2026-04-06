#pragma once

#include "sdr/decoders/core/decoder_registry.hpp"

#include <string>
#include <vector>

namespace sdr::viewers {

enum class ViewerKind {
    Text,
    Image,
    Audio,
    Telemetry,
    Table
};

struct ViewerRoute {
    ViewerKind kind{ViewerKind::Text};
    std::string title;
    std::string source_name;
};

class ViewerRouter {
public:
    [[nodiscard]] ViewerRoute route(const sdr::decoders::DecoderArtifact& artifact) const {
        using enum sdr::decoders::DecoderArtifactType;
        switch (artifact.type) {
            case Image: return {ViewerKind::Image, artifact.name, artifact.name};
            case Audio: return {ViewerKind::Audio, artifact.name, artifact.name};
            case Telemetry: return {ViewerKind::Telemetry, artifact.name, artifact.name};
            case Packets: return {ViewerKind::Table, artifact.name, artifact.name};
            case Text:
            default: return {ViewerKind::Text, artifact.name, artifact.name};
        }
    }
};

} // namespace sdr::viewers
