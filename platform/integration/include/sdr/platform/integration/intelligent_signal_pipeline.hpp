#pragma once

#include "sdr/platform/audio/voice_routing_service.hpp"
#include "sdr/platform/intelligence/auto_lock_policy.hpp"
#include "sdr/platform/intelligence/decoder_arbitrator.hpp"
#include "sdr/platform/intelligence/signal_classifier.hpp"

#include <optional>
#include <string>
#include <vector>

namespace sdr::platform::integration {

struct DetectionSnapshot {
    double center_frequency_hz {0.0};
    double occupied_bandwidth_hz {0.0};
    double snr_db {0.0};
    double dwell_ms {0.0};
    double symbol_rate_estimate {0.0};
    double drift_hz_per_s {0.0};
    double occupancy_ratio {0.0};
    bool burst {false};
    bool framed {false};
    bool tone_like {false};
    bool image_like {false};
    bool control_like {false};
    std::string band_hint {};
};

struct IntelligentDecodePlan {
    sdr::platform::intelligence::CandidateSignal signal {};
    sdr::platform::intelligence::ClassifierResult classification {};
    sdr::platform::intelligence::ArbitrationDecision arbitration {};
    std::optional<sdr::platform::audio::AudioRoutePlan> audio_route {};
    bool keep_lock {false};
};

class IntelligentSignalPipeline {
public:
    IntelligentSignalPipeline(const sdr::platform::intelligence::SignalClassifier& classifier,
                              const sdr::platform::intelligence::DecoderArbitrator& arbitrator,
                              const sdr::platform::intelligence::AutoLockPolicy& auto_lock_policy,
                              const sdr::platform::audio::VoiceRoutingService& voice_routing_service);

    [[nodiscard]] IntelligentDecodePlan build_plan(const DetectionSnapshot& snapshot,
                                                   const sdr::platform::audio::VoiceOutputProfile& voice_profile,
                                                   const std::optional<std::string>& current_decoder_id = std::nullopt,
                                                   double current_decoder_confidence = 0.0,
                                                   double seconds_since_last_success = 1e6) const;

private:
    const sdr::platform::intelligence::SignalClassifier& classifier_;
    const sdr::platform::intelligence::DecoderArbitrator& arbitrator_;
    const sdr::platform::intelligence::AutoLockPolicy& auto_lock_policy_;
    const sdr::platform::audio::VoiceRoutingService& voice_routing_service_;
};

} // namespace sdr::platform::integration
