#pragma once

#include "sdr/platform/intelligence/candidate_signal.hpp"

#include <string>
#include <vector>

namespace sdr::platform::intelligence {

struct ClassifierResult {
    ModulationFamily modulation {ModulationFamily::unknown};
    SignalDomain domain {SignalDomain::unknown};
    double confidence {0.0};
    double analog_likelihood {0.0};
    double digital_likelihood {0.0};
    double burst_likelihood {0.0};
    double continuous_likelihood {0.0};
    double estimated_bandwidth_hz {0.0};
    double estimated_symbol_rate {0.0};
    std::vector<std::string> reasons {};
};

class SignalClassifier {
public:
    [[nodiscard]] ClassifierResult classify(const CandidateSignal& signal) const;
};

[[nodiscard]] const char* to_string(ModulationFamily family);
[[nodiscard]] const char* to_string(SignalDomain domain);

} // namespace sdr::platform::intelligence
