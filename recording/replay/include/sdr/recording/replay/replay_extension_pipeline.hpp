#pragma once

#include "sdr/decoders/core/decoder_registry.hpp"
#include "sdr/identification/core/signal_identification.hpp"
#include "sdr/tx/core/tx_replay_queue.hpp"
#include "sdr/viewers/core/viewer_models.hpp"

#include <string>
#include <utility>
#include <vector>

namespace sdr::recording::replay {

struct ReplayArtifactBundle {
    sdr::identification::SignalIdentificationResult identification;
    std::vector<sdr::decoders::DecoderOutput> decoder_outputs;
    std::vector<sdr::viewers::ViewerRoute> viewer_routes;
    sdr::tx::TxReplayJob tx_job;
    sdr::tx::TxTelemetrySnapshot tx_snapshot;
};

class ReplayExtensionPipeline {
public:
    ReplayExtensionPipeline(
        const sdr::identification::ISignalIdentifier& identifier,
        const sdr::decoders::DecoderRegistry& decoders,
        sdr::tx::TxReplayQueue tx_queue,
        sdr::viewers::ViewerRouter viewer_router = {})
        : identifier_(identifier),
          decoders_(decoders),
          tx_queue_(std::move(tx_queue)),
          viewer_router_(std::move(viewer_router)) {}

    [[nodiscard]] ReplayArtifactBundle process_demodulated(
        const std::string& session_id,
        double center_frequency_hz,
        double sample_rate_sps,
        const std::vector<float>& demodulated_samples,
        const sdr::identification::SignalCandidateFeatures& features,
        const std::vector<std::string>& decoder_ids) {
        ReplayArtifactBundle bundle{};
        bundle.identification = identifier_.identify(features);

        const sdr::decoders::DecoderContext context {
            .session_id = session_id,
            .center_frequency_hz = center_frequency_hz,
            .sample_rate_sps = sample_rate_sps,
        };

        for (const auto& decoder_id : decoder_ids) {
            auto output = decoders_.run(decoder_id, context, demodulated_samples);
            for (const auto& artifact : output.artifacts) {
                bundle.viewer_routes.push_back(viewer_router_.route(artifact));
            }
            bundle.decoder_outputs.push_back(std::move(output));
        }

        sdr::tx::TxReplayJob tx_job{};
        tx_job.job_id = session_id + ":tx_replay_preview";
        tx_job.waveform.waveform_id = session_id + ":waveform";
        tx_job.waveform.label = bundle.identification.label;
        tx_job.waveform.center_frequency_hz = center_frequency_hz;
        tx_job.waveform.sample_rate_sps = sample_rate_sps;
        tx_job.waveform.sample_count = static_cast<std::uint64_t>(demodulated_samples.size());
        bundle.tx_job = tx_queue_.enqueue(
            sdr::tx::TxCapability {
                .supported = false,
                .full_duplex = false,
                .min_frequency_hz = center_frequency_hz,
                .max_frequency_hz = center_frequency_hz,
                .supported_sample_rates = {sample_rate_sps},
            },
            std::move(tx_job));
        bundle.tx_snapshot = tx_queue_.snapshot();
        return bundle;
    }

private:
    const sdr::identification::ISignalIdentifier& identifier_;
    const sdr::decoders::DecoderRegistry& decoders_;
    sdr::tx::TxReplayQueue tx_queue_;
    sdr::viewers::ViewerRouter viewer_router_;
};

} // namespace sdr::recording::replay
