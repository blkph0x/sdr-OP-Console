#include "sdr/recording/core/segmented_iq_recording_writer.hpp"

#include <cassert>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / "sdr_segmented_recording_test";
    fs::remove_all(dir);

    sdr::recording::core::SegmentedIqRecordingWriter writer(dir, {
        .session_id = "s1",
        .device_id = "d1",
        .center_frequency_hz = 100e6,
        .sample_rate_sps = 2e6,
        .iq_file_name = "capture_0.iqf32"
    }, 2);

    for (std::uint64_t packet_index = 0; packet_index < 5; ++packet_index) {
        sdr::streaming::core::StreamPacket packet(4);
        packet.metadata.packet_sequence = packet_index;
        packet.metadata.sample_count = 4;
        packet.metadata.first_sample_timestamp = packet_index * 4;
        packet.metadata.last_sample_timestamp = packet_index * 4 + 3;
        writer.append_packet(packet);
    }
    writer.finalize();

    assert(writer.index().size() == 3U);
    assert(fs::exists(dir / "segment_index.txt"));
    return 0;
}
