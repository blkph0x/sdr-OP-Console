#include "sdr/platform/analysis/unknown_signal_workbench.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    using namespace sdr::platform::analysis;

    UnknownSignalWorkbench workbench;
    std::vector<std::uint8_t> bits;
    const std::vector<std::uint8_t> sync {1,0,1,1,0,0,1,0};
    for (int frame = 0; frame < 12; ++frame) {
        bits.insert(bits.end(), sync.begin(), sync.end());
        bits.insert(bits.end(), {0,1,1,0,1,0,0,1});
    }

    const auto report = workbench.analyze_bits(bits);
    assert(report.shannon_entropy_bits > 0.7);
    assert(report.transition_density > 0.2);
    assert(!report.framing_hypotheses.empty());
    assert(!report.sync_candidates.empty());
    assert(report.sync_candidates.front().occurrences >= 3);
    return 0;
}
