#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <thread>
#include <chrono>
#include <cstring>

int main() {
    unsigned long long handle = 0;
    assert(sdr_session_create_fake("fake-session-1", 100000000.0, 2000000.0, 1500000.0, 2048, &handle) == 0);
    assert(handle != 0);

    SdrSessionSnapshotC created{};
    created.struct_size = sizeof(SdrSessionSnapshotC);
    created.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
    assert(sdr_session_get_snapshot(handle, &created) == 0);
    assert(created.state == 0);

    assert(sdr_session_retune(handle, 101100000.0) == SDR_SESSION_ERROR_INVALID_STATE);
    assert(std::strstr(sdr_session_last_error_message(), "invalid") != nullptr);

    assert(sdr_session_start(handle) == 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    SdrSessionPacketInfoC packet{};
    packet.struct_size = sizeof(SdrSessionPacketInfoC);
    packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
    assert(sdr_session_read_packet(handle, &packet) == 0);
    assert(packet.sample_count > 0);
    assert(packet.struct_size == sizeof(SdrSessionPacketInfoC));

    assert(sdr_session_retune(handle, 101100000.0) == 0);

    SdrSessionSnapshotC snapshot{};
    snapshot.struct_size = sizeof(SdrSessionSnapshotC);
    snapshot.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
    assert(sdr_session_get_snapshot(handle, &snapshot) == 0);
    assert(snapshot.total_samples_read >= packet.sample_count);
    assert(snapshot.packet_count >= 1);
    assert(snapshot.abi_version == SDR_SESSION_BRIDGE_ABI_VERSION);

    SdrSessionSnapshotC bad_snapshot{};
    bad_snapshot.struct_size = 1;
    assert(sdr_session_get_snapshot(handle, &bad_snapshot) == SDR_SESSION_ERROR_ABI_MISMATCH);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
