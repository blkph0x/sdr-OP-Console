#include "sdr/platform/integration/intelligent_signal_pipeline.hpp"

namespace sdr::platform::integration {
using namespace sdr::platform;

namespace {
[[nodiscard]] intelligence::CandidateSignal to_candidate(const DetectionSnapshot& snapshot) {
    intelligence::CandidateSignal signal {};
    signal.center_frequency_hz = snapshot.center_frequency_hz;
    signal.bandwidth_hz = snapshot.occupied_bandwidth_hz;
    signal.estimated_symbol_rate = snapshot.symbol_rate_estimate;
    signal.snr_db = snapshot.snr_db;
    signal.duration_ms = snapshot.dwell_ms;
    signal.carrier_drift_hz_per_s = snapshot.drift_hz_per_s;
    signal.occupancy_ratio = snapshot.occupancy_ratio;
    signal.burst = snapshot.burst;
    signal.likely_analog_audio = !snapshot.framed && !snapshot.image_like && !snapshot.control_like && snapshot.symbol_rate_estimate < 1000.0;
    signal.likely_framed_data = snapshot.framed;
    signal.likely_image_lines = snapshot.image_like;
    signal.likely_control_channel = snapshot.control_like;
    signal.has_tone_structure = snapshot.tone_like;
    signal.band_hint = snapshot.band_hint;
    return signal;
}
}

IntelligentSignalPipeline::IntelligentSignalPipeline(const intelligence::SignalClassifier& classifier,
                                                     const intelligence::DecoderArbitrator& arbitrator,
                                                     const intelligence::AutoLockPolicy& auto_lock_policy,
                                                     const audio::VoiceRoutingService& voice_routing_service)
    : classifier_(classifier)
    , arbitrator_(arbitrator)
    , auto_lock_policy_(auto_lock_policy)
    , voice_routing_service_(voice_routing_service) {}

IntelligentDecodePlan IntelligentSignalPipeline::build_plan(const DetectionSnapshot& snapshot,
                                                            const audio::VoiceOutputProfile& voice_profile,
                                                            const std::optional<std::string>& current_decoder_id,
                                                            double current_decoder_confidence,
                                                            double seconds_since_last_success) const {
    IntelligentDecodePlan plan {};
    plan.signal = to_candidate(snapshot);
    plan.classification = classifier_.classify(plan.signal);
    plan.arbitration = arbitrator_.choose_decoder(plan.classification, current_decoder_id);
    plan.keep_lock = auto_lock_policy_.should_hold_lock(plan.arbitration, current_decoder_confidence, seconds_since_last_success);

    if (plan.arbitration.primary.has_value() && plan.arbitration.primary->produces_audio) {
        const std::string source_kind = plan.classification.domain == intelligence::SignalDomain::control ? "control" : "voice";
        plan.audio_route = voice_routing_service_.plan_route(plan.arbitration.primary->decoder_id, source_kind, voice_profile);
    }

    return plan;
}

} // namespace sdr::platform::integration
