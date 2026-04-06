#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>

int main() {
    unsigned long long handle = 0;
    const auto rc = sdr_session_create_rtl("rtl-live", 100000000.0, 2048000.0, 1500000.0, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        assert(handle != 0);
        assert(sdr_session_start(handle) == SDR_SESSION_OK);

        SdrSessionSnapshotC snapshot{};
        snapshot.struct_size = sizeof(snapshot);
        snapshot.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
        assert(sdr_session_get_snapshot(handle, &snapshot) == SDR_SESSION_OK);

        SdrSessionPacketInfoC packet{};
        packet.struct_size = sizeof(packet);
        packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
        assert(sdr_session_read_packet(handle, &packet) == SDR_SESSION_OK);

        assert(sdr_session_stop(handle) == SDR_SESSION_OK);
        assert(sdr_session_destroy(handle) == SDR_SESSION_OK);
    } else {
        assert(rc == SDR_SESSION_ERROR_NOT_FOUND);
        assert(handle == 0);
    }
    return 0;
}
