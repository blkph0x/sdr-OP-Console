#include "sdr/decoders/core/decoder_registry.hpp"
#include "sdr/identification/core/signal_identification.hpp"
#include "sdr/recording/replay/replay_extension_pipeline.hpp"
#include "sdr/tx/core/tx_replay_queue.hpp"

#include <cassert>
#include <vector>

int main() {
    sdr::decoders::DecoderRegistry registry;
    registry.register_decoder(std::make_shared<sdr::decoders::SstvDecoder>());
    registry.register_decoder(std::make_shared<sdr::decoders::WeatherAptDecoder>());
    registry.register_decoder(std::make_shared<sdr::decoders::AprsDecoder>());

    sdr::identification::HeuristicSignalIdentifier identifier;
    sdr::tx::TxValidationPolicy tx_policy{sdr::tx::TxPolicyMode::DryRunOnly};
    sdr::tx::TxReplayQueue tx_queue{tx_policy};

    sdr::recording::replay::ReplayExtensionPipeline pipeline(identifier, registry, tx_queue);

    std::vector<float> samples(4096, 0.25f);
    const sdr::identification::SignalCandidateFeatures features {
        .bandwidth_hz = 34000.0,
        .snr_db = 14.0,
        .duration_s = 12.0,
        .spectral_entropy = 0.81,
        .kurtosis = 3.2,
        .image_like_lines = true,
        .repetitive_bursts = false,
        .audio_demod_candidate = true,
    };

    auto bundle = pipeline.process_demodulated(
        "session-001",
        137100000.0,
        60000.0,
        samples,
        features,
        {"weather_apt", "sstv", "aprs"});

    assert(bundle.identification.label == "weather_satellite_image_candidate");
    assert(bundle.identification.ambiguous);
    assert(bundle.decoder_outputs.size() == 3);
    assert(bundle.viewer_routes.size() >= 4);
    assert(bundle.decoder_outputs[0].success);
    assert(bundle.tx_job.state == sdr::tx::TxJobState::Rejected);
    assert(bundle.tx_snapshot.rejected_jobs == 1);
    return 0;
}
