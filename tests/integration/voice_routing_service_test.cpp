#include "sdr/platform/audio/voice_routing_service.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform::audio;

int main() {
    VoiceRoutingService service;
    service.set_sinks({
        {"spk", "Speakers", AudioSinkKind::speaker, true},
        {"rec", "Recorder", AudioSinkKind::recording, true},
        {"vc", "Virtual Cable", AudioSinkKind::virtual_cable, true},
    });

    VoiceOutputProfile voice_profile {"p25", true, true, 4.0, true};
    const auto voice = service.plan_route("decoder/p25", "voice", voice_profile);
    if (voice.sink_ids.size() < 3 || voice.muted) {
        std::cerr << "Voice route missing sinks\n";
        return EXIT_FAILURE;
    }

    const auto control = service.plan_route("decoder/control", "control", voice_profile);
    if (!control.muted) {
        std::cerr << "Control route should be muted\n";
        return EXIT_FAILURE;
    }

    std::cout << "voice routing ok\n";
    return EXIT_SUCCESS;
}
