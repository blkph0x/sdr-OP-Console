#include "sdr/platform/intelligence/signal_classifier.hpp"

#include <iostream>

int main() {
    sdr::platform::intelligence::SignalClassifier classifier;

    const sdr::platform::intelligence::CandidateSignal weather_signal {
        137.1e6,
        38000.0,
        0.0,
        18.0,
        120000.0,
        20.0,
        0.92,
        false,
        false,
        false,
        true,
        false,
        true,
        "weather"
    };

    const auto result = classifier.classify(weather_signal);
    if (result.domain != sdr::platform::intelligence::SignalDomain::image) {
        std::cerr << "expected image domain\n";
        return 1;
    }
    if (result.modulation != sdr::platform::intelligence::ModulationFamily::fm) {
        std::cerr << "expected FM image classification\n";
        return 1;
    }
    if (result.confidence < 0.60) {
        std::cerr << "classification confidence too low\n";
        return 1;
    }

    return 0;
}
