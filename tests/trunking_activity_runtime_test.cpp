#include "sdr/decoders/core/decoder_runtime.hpp"
#include "sdr/decoders/core/trunking_runtime.hpp"

#include <cassert>
#include <vector>

using namespace sdr::decoders::core;

int main() {
    auto registry = make_default_decoder_registry();
    assert(registry);

    std::vector<DecoderArtifact> all;

    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 9600.0;
        ctx.hints["signal_family"] = "p25";
        ctx.hints["system_id"] = "A12";
        ctx.hints["site_id"] = "4";
        ctx.hints["nac"] = "293";
        ctx.hints["talkgroup"] = "3101";
        ctx.hints["source_unit"] = "220045";
        ctx.hints["channel"] = "851.012500";
        auto r = run_live_decode_pipeline(ctx, std::vector<float>(256, 0.1F), *registry);
        all.insert(all.end(), r.artifacts.begin(), r.artifacts.end());
    }
    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 9600.0;
        ctx.hints["signal_family"] = "p25";
        ctx.hints["system_id"] = "A12";
        ctx.hints["site_id"] = "4";
        ctx.hints["nac"] = "293";
        ctx.hints["talkgroup"] = "3101";
        ctx.hints["source_unit"] = "220045";
        ctx.hints["channel"] = "851.012500";
        auto r = run_live_decode_pipeline(ctx, std::vector<float>(256, 0.1F), *registry);
        all.insert(all.end(), r.artifacts.begin(), r.artifacts.end());
    }
    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["signal_family"] = "connect_plus";
        ctx.hints["network_id"] = "18";
        ctx.hints["site_id"] = "7";
        ctx.hints["talkgroup"] = "9201";
        ctx.hints["source_radio"] = "5011";
        ctx.hints["target_lcn"] = "452.1250";
        auto r = run_live_decode_pipeline(ctx, std::vector<float>(256, 0.1F), *registry);
        all.insert(all.end(), r.artifacts.begin(), r.artifacts.end());
    }
    {
        DecoderContext ctx{};
        ctx.sample_rate_sps = 12000.0;
        ctx.hints["signal_family"] = "connect_plus";
        ctx.hints["network_id"] = "18";
        ctx.hints["site_id"] = "7";
        ctx.hints["talkgroup"] = "9302";
        ctx.hints["source_radio"] = "5011";
        ctx.hints["target_lcn"] = "452.3250";
        auto r = run_live_decode_pipeline(ctx, std::vector<float>(256, 0.1F), *registry);
        all.insert(all.end(), r.artifacts.begin(), r.artifacts.end());
    }

    const auto snapshot = build_trunking_runtime_snapshot(all);
    assert(!snapshot.latest_system.empty());
    assert(snapshot.latest_system.at("protocol") == "connect_plus");
    assert(snapshot.activity_rows.size() >= 2);
    assert(snapshot.activity_rows.front().event_count >= snapshot.activity_rows.back().event_count);
    assert(snapshot.activity_rows.front().talkgroup == "3101");

    assert(snapshot.radio_activity_rows.size() >= 2);
    assert(snapshot.radio_activity_rows.front().event_count >= snapshot.radio_activity_rows.back().event_count);
    bool found_p25_radio = false;
    for (const auto& row : snapshot.radio_activity_rows) {
        if (row.protocol == "p25" && row.radio_id == "220045" && row.last_talkgroup == "3101") {
            found_p25_radio = true;
        }
    }
    assert(found_p25_radio);

    assert(!snapshot.site_event_rows.empty());
    bool has_system_summary = false;
    bool has_grant_event = false;
    bool has_follow_event = false;
    for (const auto& row : snapshot.site_event_rows) {
        if (row.event_kind == "system_summary") {
            has_system_summary = true;
        }
        if (row.event_kind == "group_voice_grant" || row.event_kind == "grant") {
            has_grant_event = true;
        }
        if (row.event_kind == "initial_follow" || row.event_kind == "target_change") {
            has_follow_event = true;
        }
    }
    assert(has_system_summary);
    assert(has_grant_event);
    assert(has_follow_event);

    assert(!snapshot.follow_transitions.empty());
    assert(snapshot.follow_transitions.front().reason == "initial_follow");
    bool has_target_change = false;
    for (const auto& t : snapshot.follow_transitions) {
        if (t.reason == "target_change") {
            has_target_change = true;
        }
    }
    assert(has_target_change);

    return 0;
}
