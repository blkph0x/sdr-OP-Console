#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sdr::platform::analysis {

struct SyncWordCandidate {
    std::string pattern {};
    double score {0.0};
    int occurrences {0};
};

struct BitstreamFramingHypothesis {
    int bits_per_symbol {1};
    double confidence {0.0};
    std::string rationale {};
};

struct UnknownSignalReport {
    double shannon_entropy_bits {0.0};
    double transition_density {0.0};
    double burstiness {0.0};
    std::vector<BitstreamFramingHypothesis> framing_hypotheses {};
    std::vector<SyncWordCandidate> sync_candidates {};
    std::vector<std::string> notes {};
};

class UnknownSignalWorkbench {
public:
    [[nodiscard]] UnknownSignalReport analyze_bits(const std::vector<std::uint8_t>& bits) const;

private:
    [[nodiscard]] std::vector<BitstreamFramingHypothesis> derive_framing_hypotheses(const std::vector<std::uint8_t>& bits) const;
    [[nodiscard]] std::vector<SyncWordCandidate> search_sync_candidates(const std::vector<std::uint8_t>& bits) const;
};

} // namespace sdr::platform::analysis
