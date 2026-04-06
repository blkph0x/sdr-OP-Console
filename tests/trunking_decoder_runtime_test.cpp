#include "sdr/decoders/core/decoder_runtime.hpp"

#include <cassert>
#include <vector>

using namespace sdr::decoders::core;

int main() {
    auto registry = make_default_decoder_registry();
    assert(registry);

    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 9600.0;
        ctx.hints["signal_family"] = "p25";
        ctx.hints["system_id"] = "A12";
        ctx.hints["site_id"] = "4";
        ctx.hints["talkgroup"] = "3101";
        ctx.hints["source_unit"] = "220045";
        std::vector<float> samples(256, 0.2F);
        const auto result = run_live_decode_pipeline(ctx, samples, *registry);
        assert(result.plan.signal_family == "p25");
        assert(result.artifacts.size() == 3);
        assert(result.artifacts[0].decoder_id == "p25");
        assert(result.artifacts[0].metadata.at("protocol") == "p25");
        assert(result.artifacts[1].metadata.at("talkgroup") == "3101");
    }

    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["signal_family"] = "connect_plus";
        ctx.hints["network_id"] = "18";
        ctx.hints["site_id"] = "7";
        ctx.hints["talkgroup"] = "9201";
        std::vector<float> samples(256, 0.2F);
        const auto result = run_replay_decode_pipeline(ctx, samples, *registry);
        assert(result.plan.signal_family == "connect_plus");
        assert(result.artifacts.size() == 3);
        assert(result.artifacts[0].decoder_id == "connect_plus");
        assert(result.artifacts[0].metadata.at("runtime_mode") == "replay");
    }

    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["signal_family"] = "capacity_max";
        ctx.hints["network_id"] = "55";
        ctx.hints["site_id"] = "9";
        ctx.hints["talkgroup"] = "7711";
        std::vector<float> samples(256, 0.2F);
        const auto result = run_live_decode_pipeline(ctx, samples, *registry);
        assert(result.plan.signal_family == "capacity_max");
        assert(result.artifacts.size() == 3);
        assert(result.artifacts[0].decoder_id == "capacity_max");
        const auto summaries = summarize_artifacts(result.artifacts, 24);
        assert(summaries.size() == 3);
        assert(summaries[0].payload_preview.size() <= 24);
    }

    return 0;
}
