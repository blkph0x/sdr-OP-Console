#include "sdr/detection/fixed_threshold/fixed_threshold_detector.hpp"
#include "sdr/detection/core/detector_runtime.hpp"
#include "sdr/dsp/core/complex_buffer.hpp"
#include "sdr/recording/core/iq_recording_writer.hpp"
#include "sdr/recording/replay/iq_replay_runner.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;
    const auto out_dir = fs::temp_directory_path() / "sdr_record_replay_test";
    fs::remove_all(out_dir);

    sdr::recording::core::RecordingManifest manifest {
        .session_id = "session-1",
        .device_id = "fake-1",
        .center_frequency_hz = 100'000'000.0,
        .sample_rate_sps = 1'024'000.0,
        .iq_file_name = "capture.iqf32"
    };
    sdr::recording::core::IqRecordingWriter writer(out_dir, manifest);

    sdr::streaming::core::StreamPacket packet(2048);
    packet.metadata.sample_count = 2048;
    for (std::size_t i = 0; i < 2048; ++i) {
        const auto phase = static_cast<float>((2.0 * 3.14159265358979323846 * 120.0 * static_cast<double>(i)) / 2048.0);
        packet.samples.span()[i] = {std::cos(phase), std::sin(phase)};
    }
    writer.append_packet(packet);
    writer.flush_manifest();

    sdr::detection::core::DetectorRuntime runtime;
    runtime.add_detector(std::make_unique<sdr::detection::fixed_threshold::FixedThresholdDetector>(sdr::detection::fixed_threshold::FixedThresholdConfig{.threshold_db = -20.0f, .min_snr_db = 2.0f}));

    sdr::recording::replay::IqReplayRunner runner(
        {.chunk_samples = 1024, .center_frequency_hz = 100'000'000.0, .sample_rate_sps = 1'024'000.0},
        {.fft_size = 256, .hop_size = 128, .average_count = 2},
        runtime);

    auto summary = runner.run_file(out_dir / "capture.iqf32");
    assert(summary.chunks_processed >= 1);
    assert(summary.frames_processed >= 1);
    assert(summary.events_detected >= 1);
    assert(fs::exists(out_dir / "manifest.txt"));
    return 0;
}
