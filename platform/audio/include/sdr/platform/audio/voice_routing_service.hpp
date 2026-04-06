#pragma once

#include <string>
#include <vector>

namespace sdr::platform::audio {

enum class AudioSinkKind {
    speaker,
    headphones,
    virtual_cable,
    recording,
    alert
};

struct AudioSink {
    std::string sink_id {};
    std::string display_name {};
    AudioSinkKind kind {AudioSinkKind::speaker};
    bool available {true};
};

struct VoiceOutputProfile {
    std::string decoder_family {};
    bool record_by_default {false};
    bool mute_control_channels {true};
    double preferred_gain_db {0.0};
    bool de_emphasis {false};
};

struct AudioRoutePlan {
    std::string source_id {};
    std::vector<std::string> sink_ids {};
    double normalized_gain_db {0.0};
    bool muted {false};
    std::vector<std::string> tags {};
};

class VoiceRoutingService {
public:
    void set_sinks(std::vector<AudioSink> sinks);

    [[nodiscard]] AudioRoutePlan plan_route(const std::string& source_id,
                                            const std::string& source_kind,
                                            const VoiceOutputProfile& profile) const;

private:
    std::vector<AudioSink> sinks_ {};
};

} // namespace sdr::platform::audio
