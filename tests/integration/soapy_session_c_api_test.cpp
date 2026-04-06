#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>

int main() {
    unsigned long long handle = 0;
    const auto rc = sdr_session_create_soapy("soapy-live", 100000000.0, 2000000.0, 1500000.0, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        assert(handle != 0);
        assert(sdr_session_start(handle) == SDR_SESSION_OK);
        SdrSessionSnapshotC snapshot{};
        snapshot.struct_size = sizeof(snapshot);
        snapshot.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
        assert(sdr_session_get_snapshot(handle, &snapshot) == SDR_SESSION_OK);
        assert(snapshot.state != 0);

        SdrSessionPacketInfoC packet{};
        packet.struct_size = sizeof(packet);
        packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
        const auto read_rc = sdr_session_read_packet(handle, &packet);
        assert(read_rc == SDR_SESSION_OK || read_rc == SDR_SESSION_ERROR_INVALID_STATE);
        if (read_rc == SDR_SESSION_OK) {
            assert(packet.sample_count > 0);
            assert(packet.last_sample_timestamp >= packet.first_sample_timestamp);
        }

        assert(sdr_session_retune(handle, 101000000.0) == SDR_SESSION_OK);
        assert(sdr_session_stop(handle) == SDR_SESSION_OK);
        assert(sdr_session_destroy(handle) == SDR_SESSION_OK);
    } else {
        assert(rc == SDR_SESSION_ERROR_NOT_FOUND);
        assert(handle == 0);
    }
    return 0;
}
