#include "sdr/decoders/core/decoder_registry.hpp"
#include "sdr/decoders/image/sstv/sstv_decoder.hpp"
#include "sdr/decoders/image/weather_apt/weather_apt_decoder.hpp"
#include "sdr/decoders/protocols/aprs/aprs_decoder.hpp"
#include "sdr/decoders/protocols/p25/p25_decoder.hpp"
#include "sdr/decoders/protocols/connect_plus/connect_plus_decoder.hpp"
#include "sdr/decoders/protocols/capacity_max/capacity_max_decoder.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <vector>

using namespace sdr::decoders::core;

int main() {
    auto registry = std::make_shared<DecoderRegistry>();
    registry->register_decoder(std::make_shared<sdr::decoders::image::sstv::SstvDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::image::weather_apt::WeatherAptDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::aprs::AprsDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::p25::P25Decoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::connect_plus::ConnectPlusDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::capacity_max::CapacityMaxDecoder>());
    registry->register_decoder(std::make_shared<sdr::decoders::protocols::aprs::AprsDecoder>());

    const auto ids = registry->list_ids();
    assert(ids.size() == 6);

    DecoderPipeline pipeline{registry};
    std::vector<float> samples(4096, 0.1F);

    DecoderContext aprs_ctx{};
    aprs_ctx.sample_rate_sps = 12000.0;
    aprs_ctx.hints["signal_family"] = "aprs";
    aprs_ctx.hints["frame"] = "VK2ABC>APRS,WIDE1-1:=3351.12S/15112.34E-Test";
    const auto aprs_artifacts = pipeline.run(aprs_ctx, samples);
    assert(!aprs_artifacts.empty());
    bool saw_aprs = false;
    for (const auto& artifact : aprs_artifacts) {
        if (artifact.decoder_id == "aprs") {
            saw_aprs = true;
        }
        assert(artifact.decoder_id != "sstv");
    }
    assert(saw_aprs);

    DecoderContext weather_ctx{};
    weather_ctx.sample_rate_sps = 41600.0;
    weather_ctx.hints["signal_family"] = "weather_apt";
    weather_ctx.hints["satellite"] = "NOAA-19";
    const auto weather_artifacts = pipeline.run(weather_ctx, samples);
    bool saw_weather = false;
    bool saw_sstv = false;
    for (const auto& artifact : weather_artifacts) {
        saw_weather = saw_weather || artifact.decoder_id == "weather_apt";
        saw_sstv = saw_sstv || artifact.decoder_id == "sstv";
    }
    assert(saw_weather);
    assert(saw_sstv);

    DecoderContext unknown_ctx{};
    unknown_ctx.sample_rate_sps = 11025.0;
    const auto unknown_artifacts = pipeline.run(unknown_ctx, samples);
    assert(unknown_artifacts.size() >= 3);

    std::cout << "sdr_decoder_registry_pipeline_test passed\n";
    return 0;
}
