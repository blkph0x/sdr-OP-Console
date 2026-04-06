#pragma once
#include "sdr/decoders/core/decoder_types.hpp"

namespace sdr::decoders::protocols::connect_plus {

class ConnectPlusDecoder final : public sdr::decoders::core::IDecoder {
public:
    std::string_view id() const override { return "connect_plus"; }
    std::vector<sdr::decoders::core::DecoderArtifact> decode(
        const sdr::decoders::core::DecoderContext& context,
        const std::vector<float>& samples) const override;
};

} // namespace sdr::decoders::protocols::connect_plus
