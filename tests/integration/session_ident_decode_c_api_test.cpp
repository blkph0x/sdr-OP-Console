#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <cstring>

int main() {
    unsigned long long handle = 0;
    assert(sdr_session_create_fake("FAKE-ID-DECODE", 137100000.0, 48000.0, 48000.0, 4096, &handle) == 0);
    assert(handle != 0);
    assert(sdr_session_start(handle) == 0);

    SdrSessionPacketInfoC packet{};
    packet.struct_size = sizeof(packet);
    packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;

    bool saw_identification = false;
    for (int i = 0; i < 8; ++i) {
        assert(sdr_session_read_packet(handle, &packet) == 0);

        SdrLiveIdentificationC identification{};
        identification.struct_size = sizeof(identification);
        identification.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;
        const int rc = sdr_session_get_latest_identification(handle, &identification);
        if (rc == 0) {
            assert(std::strlen(identification.label) > 0);
            size_t route_count = 0;
            assert(sdr_session_get_latest_viewer_routes(handle, nullptr, 0, &route_count) == 0);
            if (route_count > 0) {
                SdrViewerRouteC routes[8]{};
                assert(sdr_session_get_latest_viewer_routes(handle, routes, 8, &route_count) == 0);
                assert(route_count > 0);
                assert(std::strlen(routes[0].title) > 0);
            }
            saw_identification = true;
            break;
        }
    }

    assert(saw_identification);
    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
