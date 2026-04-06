#include "sdr/trunking/core/trunking_models.hpp"
#include "sdr/decoders/protocols/p25/p25_trunking.hpp"
#include "sdr/decoders/protocols/connect_plus/connect_plus_trunking.hpp"
#include "sdr/decoders/protocols/capacity_max/capacity_max_trunking.hpp"

#include <cassert>

int main() {
    using namespace sdr;

    const trunking::ControlChannelFrame frame{
        .protocol = trunking::ProtocolKind::P25,
        .timestamp_seconds = 12.5,
        .symbols = {1, 2, 3, 4}
    };

    decoders::protocols::p25::P25ControlChannelDecoder p25_decoder;
    auto p25_state = decoders::protocols::p25::make_default_state();
    p25_state.upsert_channel({12, 851012500.0, 806012500.0, 12500.0});
    const auto p25_grants = p25_decoder.decode(frame);
    assert(p25_grants.size() == 1);
    p25_state.apply_grant(p25_grants.front());
    const decoders::protocols::p25::P25FollowController p25_follow;
    const auto p25_plan = p25_follow.follow_latest(p25_state);
    assert(p25_plan.valid);
    assert(p25_plan.talkgroup_id == 101);

    decoders::protocols::connect_plus::ConnectPlusControlDecoder cp_decoder;
    auto cp_state = decoders::protocols::connect_plus::make_default_state();
    cp_state.upsert_channel({7, 461112500.0, 466112500.0, 12500.0});
    const auto cp_grants = cp_decoder.decode({trunking::ProtocolKind::ConnectPlus, 3.0, {9}});
    assert(cp_grants.size() == 1);
    cp_state.apply_grant(cp_grants.front());
    const decoders::protocols::connect_plus::ConnectPlusFollowController cp_follow;
    const auto cp_plan = cp_follow.follow_latest(cp_state);
    assert(cp_plan.valid);
    assert(cp_plan.talkgroup_id == 2201);

    decoders::protocols::capacity_max::CapacityMaxControlDecoder cm_decoder;
    auto cm_state = decoders::protocols::capacity_max::make_default_state();
    cm_state.upsert_channel({19, 463787500.0, 468787500.0, 12500.0});
    const auto cm_grants = cm_decoder.decode({trunking::ProtocolKind::CapacityMax, 9.0, {5, 7}});
    assert(cm_grants.size() == 1);
    cm_state.apply_grant(cm_grants.front());
    const decoders::protocols::capacity_max::CapacityMaxFollowController cm_follow;
    const auto cm_plan = cm_follow.follow_latest(cm_state);
    assert(cm_plan.valid);
    assert(cm_plan.talkgroup_id == 3305);

    const auto artifact = trunking::summarize_grant(cm_grants.front());
    assert(!artifact.payload_preview.empty());

    return 0;
}
