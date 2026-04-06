#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <cstring>

int main() {
    unsigned long long handle = 0;
    assert(sdr_session_create_fake("FAKE-ARTIFACTS", 137100000.0, 48000.0, 48000.0, 4096, &handle) == 0);
    assert(handle != 0);
    assert(sdr_session_start(handle) == 0);

    SdrSessionPacketInfoC packet{};
    packet.struct_size = sizeof(packet);
    packet.abi_version = SDR_SESSION_BRIDGE_ABI_VERSION;

    bool saw_artifact = false;
    for (int i = 0; i < 8; ++i) {
        assert(sdr_session_read_packet(handle, &packet) == 0);
        size_t artifact_count = 0;
        assert(sdr_session_get_latest_decoder_artifacts(handle, nullptr, 0, &artifact_count) == 0);
        if (artifact_count > 0) {
            SdrDecoderArtifactSummaryC artifacts[8]{};
            assert(sdr_session_get_latest_decoder_artifacts(handle, artifacts, 8, &artifact_count) == 0);
            assert(artifact_count > 0);
            assert(std::strlen(artifacts[0].decoder_id) > 0);
            assert(std::strlen(artifacts[0].artifact_name) > 0);
            saw_artifact = true;
            break;
        }
    }

    assert(saw_artifact);
    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
