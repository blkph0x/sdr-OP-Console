#include "sdr/decoders/interop/trunking_c_api.hpp"

#include <cassert>
#include <string>
#include <cstring>

namespace {
template <typename T>
T make_item() {
    T item{};
    item.header.struct_size = sizeof(T);
    item.header.abi_version = SDR_TRUNKING_BRIDGE_ABI_VERSION;
    return item;
}
}

int main() {
    assert(sdr_trunking_build_demo_snapshot() == SDR_TRUNKING_BRIDGE_OK);

    std::size_t count = 0;
    SdrTrunkingSystemSummaryC summary = make_item<SdrTrunkingSystemSummaryC>();
    assert(sdr_trunking_copy_system_summary(&summary, 1, &count) == SDR_TRUNKING_BRIDGE_OK);
    assert(count == 1);
    assert(std::string(summary.protocol) == "p25");

    SdrTrunkingActivityRowC activity[4];
    for (auto& row : activity) row = make_item<SdrTrunkingActivityRowC>();
    assert(sdr_trunking_copy_activity_rows(activity, 4, &count) == SDR_TRUNKING_BRIDGE_OK);
    assert(count >= 1);
    assert(std::string(activity[0].talkgroup) == "3101");

    SdrRadioActivityRowC radio[4];
    for (auto& row : radio) row = make_item<SdrRadioActivityRowC>();
    assert(sdr_trunking_copy_radio_activity_rows(radio, 4, &count) == SDR_TRUNKING_BRIDGE_OK);
    assert(count >= 1);
    assert(std::string(radio[0].radio_id) == "22045");

    SdrTrunkingFollowTransitionC follow[4];
    for (auto& row : follow) row = make_item<SdrTrunkingFollowTransitionC>();
    assert(sdr_trunking_copy_follow_transitions(follow, 4, &count) == SDR_TRUNKING_BRIDGE_OK);
    assert(count >= 1);
    assert(std::string(follow[0].to_target) == "TG 3101");

    SdrTrunkingActivityRowC bad = make_item<SdrTrunkingActivityRowC>();
    bad.header.abi_version = 999;
    assert(sdr_trunking_copy_activity_rows(&bad, 1, &count) == SDR_TRUNKING_BRIDGE_ABI_MISMATCH);
    assert(std::strlen(sdr_trunking_bridge_last_error_message()) > 0);

    return 0;
}
