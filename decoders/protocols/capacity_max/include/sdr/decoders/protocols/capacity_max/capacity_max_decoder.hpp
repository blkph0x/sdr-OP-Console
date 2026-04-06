#pragma once
#include "sdr/decoders/core/decoder_types.hpp"

namespace sdr::decoders::protocols::capacity_max {

class CapacityMaxDecoder final : public sdr::decoders::core::IDecoder {
public:
    std::string_view id() const override { return "capacity_max"; }
    std::vector<sdr::decoders::core::DecoderArtifact> decode(
        const sdr::decoders::core::DecoderContext& context,
        const std::vector<float>& samples) const override;
};

} // namespace sdr::decoders::protocols::capacity_max
