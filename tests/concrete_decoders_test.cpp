#include "sdr/decoders/core/decoder_types.hpp"
#include "sdr/decoders/image/sstv/sstv_decoder.hpp"
#include "sdr/decoders/image/weather_apt/weather_apt_decoder.hpp"
#include "sdr/decoders/protocols/aprs/aprs_decoder.hpp"
#include <cassert>
#include <iostream>

using namespace sdr::decoders::core;

int main() {
    std::vector<float> samples(4096);
    for (std::size_t i = 0; i < samples.size(); ++i) {
        samples[i] = static_cast<float>((static_cast<int>(i % 128) - 64) / 64.0);
    }

    {
        sdr::decoders::image::sstv::SstvDecoder decoder;
        DecoderContext ctx{};
        ctx.sample_rate_sps = 11025.0;
        ctx.hints["sstv_mode"] = "Martin M1";
        const auto out = decoder.decode(ctx, samples);
        assert(out.size() == 2);
        assert(out[0].success);
        assert(out[0].type == ArtifactType::image);
        assert(out[0].metadata.at("mode") == "Martin M1");
        assert(out[0].payload_preview.find("\n") != std::string::npos);
        assert(out[1].type == ArtifactType::text);
    }

    {
        sdr::decoders::image::weather_apt::WeatherAptDecoder decoder;
        DecoderContext ctx{};
        ctx.sample_rate_sps = 41600.0;
        ctx.hints["satellite"] = "NOAA-19";
        const auto out = decoder.decode(ctx, samples);
        assert(out.size() == 2);
        assert(out[0].success);
        assert(out[0].type == ArtifactType::image);
        assert(out[0].metadata.at("satellite") == "NOAA-19");
        assert(out[1].type == ArtifactType::telemetry);
        assert(out[1].payload_preview.find("NOAA-19") != std::string::npos);
    }

    {
        sdr::decoders::protocols::aprs::AprsDecoder decoder;
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["frame"] = "VK2ABC>APRS,WIDE1-1:>Beacon preview";
        const auto out = decoder.decode(ctx, samples);
        assert(out.size() == 2);
        assert(out[0].success);
        assert(out[0].type == ArtifactType::packet_table);
        assert(out[0].payload_preview.find("VK2ABC") != std::string::npos);
        assert(out[0].metadata.at("destination") == "APRS");
        assert(out[1].payload_preview.find("Beacon") != std::string::npos);
    }

    {
        sdr::decoders::protocols::aprs::AprsDecoder decoder;
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["frame"] = "VK2ABC>APRS:=3351.12S/15112.34E-Test";
        const auto out = decoder.decode(ctx, samples);
        assert(out.size() == 3);
        assert(out[2].type == ArtifactType::telemetry);
        assert(out[2].metadata.at("position_candidate") == "true");
    }

    std::cout << "sdr_concrete_decoders_test passed\n";
    return 0;
}
