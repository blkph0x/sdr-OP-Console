#include "sdr/decoders/core/decoder_runtime.hpp"

#include <cassert>
#include <vector>

using namespace sdr::decoders::core;

int main() {
    auto registry = make_default_decoder_registry();
    assert(registry);
    const auto ids = registry->list_ids();
    assert(ids.size() == 6);

    DecoderContext weather_ctx{};
    weather_ctx.sample_rate_sps = 41600.0;
    weather_ctx.hints["signal_family"] = "weather_apt";
    weather_ctx.hints["satellite"] = "NOAA-19";

    std::vector<float> weather_samples(1024, 0.25F);
    const auto replay_result = run_replay_decode_pipeline(weather_ctx, weather_samples, *registry);
    assert(replay_result.plan.signal_family == "weather_apt");
    assert(replay_result.artifacts.size() >= 2);
    assert(replay_result.artifacts.front().metadata.at("runtime_mode") == "replay");

    const auto summaries = summarize_artifacts(replay_result.artifacts, 32);
    assert(!summaries.empty());
    assert(summaries.front().payload_preview.size() <= 32);

    DecoderContext aprs_ctx{};
    aprs_ctx.sample_rate_sps = 12000.0;
    aprs_ctx.hints["signal_family"] = "aprs";
    aprs_ctx.hints["frame"] = "CALL1>APRS,WIDE1-1:>Hello world from APRS";

    std::vector<float> aprs_samples(256, 0.1F);
    const auto live_result = run_live_decode_pipeline(aprs_ctx, aprs_samples, *registry);
    assert(live_result.plan.signal_family == "aprs");
    assert(!live_result.artifacts.empty());
    assert(live_result.artifacts.front().metadata.at("runtime_mode") == "live");

    return 0;
}


// trunking runtime coverage moved to separate test
