#pragma once
#include "sdr/decoders/core/decoder_types.hpp"

namespace sdr::decoders::image::weather_apt {

class WeatherAptDecoder final : public sdr::decoders::core::IDecoder {
public:
    std::string_view id() const override { return "weather_apt"; }
    std::vector<sdr::decoders::core::DecoderArtifact> decode(
        const sdr::decoders::core::DecoderContext& context,
        const std::vector<float>& samples) const override;
};

} // namespace sdr::decoders::image::weather_apt
