#include "sdr/platform/audio/voice_routing_service.hpp"
#include "sdr/platform/integration/intelligent_signal_pipeline.hpp"
#include "sdr/platform/intelligence/auto_lock_policy.hpp"
#include "sdr/platform/intelligence/decoder_arbitrator.hpp"
#include "sdr/platform/intelligence/decoder_registry.hpp"
#include "sdr/platform/intelligence/signal_classifier.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform;

int main() {
    intelligence::DecoderRegistry registry;
    registry.register_default_decoders();

    intelligence::SignalClassifier classifier;
    intelligence::DecoderArbitrator arbitrator {registry};
    intelligence::AutoLockPolicy lock_policy;

    audio::VoiceRoutingService routing;
    routing.set_sinks({{"spk", "Speakers", audio::AudioSinkKind::speaker, true}});
    audio::VoiceOutputProfile profile {"nfm", false, true, 0.0, false};

    integration::IntelligentSignalPipeline pipeline {classifier, arbitrator, lock_policy, routing};
    integration::DetectionSnapshot snapshot {};
    snapshot.center_frequency_hz = 162550000.0;
    snapshot.occupied_bandwidth_hz = 12500.0;
    snapshot.snr_db = 16.0;
    snapshot.dwell_ms = 450.0;
    snapshot.symbol_rate_estimate = 0.0;
    snapshot.drift_hz_per_s = 1.0;
    snapshot.occupancy_ratio = 0.9;
    snapshot.burst = false;
    snapshot.band_hint = "weather";

    const auto plan = pipeline.build_plan(snapshot, profile, std::nullopt, 0.0, 10.0);
    if (!plan.arbitration.primary.has_value()) {
        std::cerr << "Expected primary decoder\n";
        return EXIT_FAILURE;
    }
    if (!plan.audio_route.has_value()) {
        std::cerr << "Expected audio route\n";
        return EXIT_FAILURE;
    }

    std::cout << "intelligent pipeline ok\n";
    return EXIT_SUCCESS;
}
