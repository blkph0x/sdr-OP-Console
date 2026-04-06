#pragma once

#include "sdr/detection/core/detector_runtime.hpp"
#include "sdr/dsp/spectrum/overlap_psd_processor.hpp"

#include <complex>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace sdr::recording::replay {

struct ReplayConfig {
    std::size_t chunk_samples {4096};
    double center_frequency_hz {100'000'000.0};
    double sample_rate_sps {2'000'000.0};
};

struct ReplaySummary {
    std::size_t chunks_processed {0};
    std::size_t frames_processed {0};
    std::size_t events_detected {0};
};

class IqReplayRunner {
public:
    IqReplayRunner(
        ReplayConfig replay_config,
        sdr::dsp::spectrum::OverlapPsdConfig psd_config,
        sdr::detection::core::DetectorRuntime& detector_runtime)
        : replay_config_(replay_config),
          processor_(psd_config),
          detector_runtime_(detector_runtime) {}

    [[nodiscard]] ReplaySummary run_file(const std::filesystem::path& iq_path) {
        std::ifstream in(iq_path, std::ios::binary | std::ios::in);
        if (!in.is_open()) {
            throw std::runtime_error("failed to open IQ file for replay");
        }

        ReplaySummary summary;
        std::vector<std::complex<float>> chunk(replay_config_.chunk_samples);
        std::uint64_t frame_index = 1;

        while (true) {
            std::size_t samples_read = 0;
            for (; samples_read < chunk.size(); ++samples_read) {
                float i = 0.0f;
                float q = 0.0f;
                in.read(reinterpret_cast<char*>(&i), sizeof(float));
                if (!in.good()) {
                    break;
                }
                in.read(reinterpret_cast<char*>(&q), sizeof(float));
                if (!in.good()) {
                    break;
                }
                chunk[samples_read] = {i, q};
            }
            if (samples_read == 0U) {
                break;
            }

            ++summary.chunks_processed;
            auto frames = processor_.process(
                std::span<const std::complex<float>>(chunk.data(), samples_read),
                replay_config_.center_frequency_hz,
                replay_config_.sample_rate_sps);
            summary.frames_processed += frames.size();
            for (const auto& frame : frames) {
                auto result = detector_runtime_.process(frame, {
                    .frame_index = frame_index++,
                    .center_frequency_hz = frame.center_frequency_hz,
                    .sample_rate_sps = frame.sample_rate_sps,
                });
                summary.events_detected += result.events.size();
            }

            if (samples_read < chunk.size()) {
                break;
            }
        }
        return summary;
    }

private:
    ReplayConfig replay_config_;
    sdr::dsp::spectrum::OverlapPsdProcessor processor_;
    sdr::detection::core::DetectorRuntime& detector_runtime_;
};

} // namespace sdr::recording::replay
