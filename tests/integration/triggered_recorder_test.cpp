#include "sdr/recording/core/iq_recording_writer.hpp"
#include "sdr/recording/triggers/triggered_recorder.hpp"

#include <filesystem>
#include <iostream>

int main() {
    namespace fs = std::filesystem;
    namespace streaming = sdr::streaming::core;
    const auto dir = fs::temp_directory_path() / "sdr_triggered_recorder_test";
    fs::remove_all(dir);

    sdr::recording::core::IqRecordingWriter writer(dir, {
        .session_id = "triggered-001",
        .device_id = "fake-001",
        .center_frequency_hz = 100e6,
        .sample_rate_sps = 2e6,
        .iq_file_name = "capture.iqf32",
    });
    sdr::recording::triggers::TriggeredRecorder recorder(writer, {.pre_trigger_packets = 2, .post_trigger_packets = 1});

    for (std::size_t i = 0; i < 3; ++i) {
        streaming::StreamPacket packet(4);
        packet.metadata.sample_count = 4;
        auto span = packet.samples.span();
        span[0] = {1.0f, 0.0f};
        span[1] = {0.0f, 1.0f};
        span[2] = {0.5f, -0.5f};
        span[3] = {-1.0f, 0.0f};
        recorder.push_packet(packet);
    }

    recorder.on_events({{"fixed_threshold", 1, 100.1e6, -10.0f, -20.0f, 10.0f, 0.8f}});
    streaming::StreamPacket trailing(4);
    trailing.metadata.sample_count = 4;
    recorder.push_packet(trailing);
    recorder.finalize();

    if (!recorder.triggered()) {
        std::cerr << "recorder was not triggered\n";
        return 1;
    }
    if (!fs::exists(dir / "capture.iqf32") || fs::file_size(dir / "capture.iqf32") == 0U) {
        std::cerr << "capture file missing\n";
        return 1;
    }
    return 0;
}
