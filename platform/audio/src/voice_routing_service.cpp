#include "sdr/platform/audio/voice_routing_service.hpp"

#include <algorithm>

namespace sdr::platform::audio {
void VoiceRoutingService::set_sinks(std::vector<AudioSink> sinks) {
    sinks_ = std::move(sinks);
}

AudioRoutePlan VoiceRoutingService::plan_route(const std::string& source_id,
                                               const std::string& source_kind,
                                               const VoiceOutputProfile& profile) const {
    AudioRoutePlan plan {};
    plan.source_id = source_id;
    plan.normalized_gain_db = std::clamp(profile.preferred_gain_db, -18.0, 12.0);
    plan.tags.push_back(profile.decoder_family);

    if (source_kind == "control" && profile.mute_control_channels) {
        plan.muted = true;
        plan.tags.push_back("control-muted");
        return plan;
    }

    for (const auto& sink : sinks_) {
        if (!sink.available) {
            continue;
        }
        if (sink.kind == AudioSinkKind::speaker || sink.kind == AudioSinkKind::headphones || sink.kind == AudioSinkKind::virtual_cable) {
            plan.sink_ids.push_back(sink.sink_id);
        }
        if (profile.record_by_default && sink.kind == AudioSinkKind::recording) {
            plan.sink_ids.push_back(sink.sink_id);
        }
    }

    if (profile.de_emphasis) {
        plan.tags.push_back("de-emphasis");
    }
    if (profile.record_by_default) {
        plan.tags.push_back("record");
    }
    return plan;
}

} // namespace sdr::platform::audio
