#include "sdr/decoders/core/decoder_registry.hpp"
#include "sdr/identification/core/signal_identification.hpp"
#include "sdr/streaming/live/live_extension_pipeline.hpp"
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

    sdr::streaming::live::LiveExtensionPipeline pipeline(identifier, registry, tx_queue);

    std::vector<float> samples(2048, 0.35f);
    const sdr::identification::SignalCandidateFeatures features{
        .bandwidth_hz = 34000.0,
        .snr_db = 13.0,
        .duration_s = 6.0,
        .spectral_entropy = 0.83,
        .kurtosis = 3.1,
        .image_like_lines = true,
        .repetitive_bursts = false,
        .audio_demod_candidate = true,
    };

    auto bundle = pipeline.process_window(
        "live-session-001",
        7,
        137100000.0,
        60000.0,
        samples,
        features,
        {},
        sdr::tx::TxCapability{.supported=false, .full_duplex=false, .min_frequency_hz=137100000.0, .max_frequency_hz=137100000.0, .supported_sample_rates={60000.0}});

    assert(bundle.sequence == 7);
    assert(bundle.identification.label == "weather_satellite_image_candidate");
    assert(bundle.selected_decoders.size() == 2);
    assert(bundle.decoder_outputs.size() == 2);
    assert(bundle.viewer_routes.size() >= 3);
    assert(bundle.tx_job.state == sdr::tx::TxJobState::Rejected);
    assert(bundle.tx_snapshot.rejected_jobs == 1);
    return 0;
}
