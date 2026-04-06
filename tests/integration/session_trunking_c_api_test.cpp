#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <cstring>

int main() {
    unsigned long long handle = 0;
    assert(sdr_session_create_fake("FAKE-TRUNK", 851012500.0, 960000.0, 960000.0, 4096, &handle) == 0);
    assert(handle != 0);
    assert(sdr_session_start(handle) == 0);

    SdrSessionPacketInfoC packet{};
    packet.struct_size = sizeof(packet);
    packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;

    size_t grant_count = 0;
    for (int i = 0; i < 8; ++i) {
        assert(sdr_session_read_packet(handle, &packet) == 0);
        assert(sdr_session_get_latest_trunking_grants(handle, nullptr, 0, &grant_count) == 0);
        if (grant_count > 0) break;
    }
    assert(grant_count > 0);

    SdrTrunkingSystemSummaryC summary{};
    summary.struct_size = sizeof(summary);
    summary.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
    assert(sdr_session_get_latest_trunking_system(handle, &summary) == 0);
    assert(summary.protocol_kind != 0);
    assert(std::strlen(summary.system_id) > 0);

    SdrTrunkingGrantEventC grants[8]{};
    assert(sdr_session_get_latest_trunking_grants(handle, grants, 8, &grant_count) == 0);
    assert(grant_count > 0);
    assert(grants[0].talkgroup_id != 0);
    assert(grants[0].assigned_frequency_hz > 0.0);

    SdrTrunkingFollowStatusC follow{};
    follow.struct_size = sizeof(follow);
    follow.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
    assert(sdr_session_get_trunking_follow_status(handle, &follow) == 0);
    assert(follow.valid == 1);
    assert(follow.target_frequency_hz > 0.0);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
