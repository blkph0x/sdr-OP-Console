#include "sdr/platform/intelligence/auto_lock_policy.hpp"
#include "sdr/platform/intelligence/decoder_arbitrator.hpp"
#include "sdr/platform/intelligence/decoder_registry.hpp"

#include <iostream>

int main() {
    sdr::platform::intelligence::DecoderRegistry registry;
    registry.register_default_decoders();

    const sdr::platform::intelligence::ClassifierResult classification {
        sdr::platform::intelligence::ModulationFamily::fsk,
        sdr::platform::intelligence::SignalDomain::control,
        0.82,
        0.10,
        0.88,
        0.10,
        0.90,
        12500.0,
        4800.0,
        {"stable framing"}
    };

    sdr::platform::intelligence::DecoderArbitrator arbitrator(registry);
    const auto decision = arbitrator.choose_decoder(classification);
    if (!decision.primary.has_value()) {
        std::cerr << "expected primary decoder\n";
        return 1;
    }
    if (decision.primary->decoder_id != "control_fsk") {
        std::cerr << "unexpected primary decoder: " << decision.primary->decoder_id << '\n';
        return 1;
    }

    sdr::platform::intelligence::AutoLockPolicy lock_policy;
    if (!lock_policy.should_hold_lock(decision, decision.primary->score, 2.0)) {
        std::cerr << "expected lock hold\n";
        return 1;
    }

    return 0;
}
