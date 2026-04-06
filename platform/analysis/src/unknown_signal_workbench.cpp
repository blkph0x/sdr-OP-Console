#include "sdr/platform/analysis/unknown_signal_workbench.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace sdr::platform::analysis {

namespace {
[[nodiscard]] double clamp01(double value) {
    return std::clamp(value, 0.0, 1.0);
}

[[nodiscard]] std::string pattern_to_string(std::uint32_t pattern, int width) {
    std::string text;
    text.reserve(static_cast<std::size_t>(width));
    for (int index = width - 1; index >= 0; --index) {
        text.push_back(((pattern >> index) & 1U) != 0U ? '1' : '0');
    }
    return text;
}
}

UnknownSignalReport UnknownSignalWorkbench::analyze_bits(const std::vector<std::uint8_t>& bits) const {
    UnknownSignalReport report {};
    if (bits.empty()) {
        report.notes.push_back("no bits available for analysis");
        return report;
    }

    const auto ones = static_cast<double>(std::count(bits.begin(), bits.end(), static_cast<std::uint8_t>(1)));
    const double zeros = static_cast<double>(bits.size()) - ones;
    const double p0 = zeros / static_cast<double>(bits.size());
    const double p1 = ones / static_cast<double>(bits.size());

    if (p0 > 0.0) {
        report.shannon_entropy_bits -= p0 * std::log2(p0);
    }
    if (p1 > 0.0) {
        report.shannon_entropy_bits -= p1 * std::log2(p1);
    }

    int transitions = 0;
    int burst_edges = 0;
    for (std::size_t i = 1; i < bits.size(); ++i) {
        if (bits[i] != bits[i - 1]) {
            ++transitions;
        }
        if (i >= 2 && bits[i - 2] == 0 && bits[i - 1] == 1 && bits[i] == 1) {
            ++burst_edges;
        }
    }

    report.transition_density = bits.size() > 1 ? static_cast<double>(transitions) / static_cast<double>(bits.size() - 1) : 0.0;
    report.burstiness = bits.size() > 2 ? static_cast<double>(burst_edges) / static_cast<double>(bits.size() - 2) : 0.0;
    report.framing_hypotheses = derive_framing_hypotheses(bits);
    report.sync_candidates = search_sync_candidates(bits);

    if (report.shannon_entropy_bits < 0.25) {
        report.notes.push_back("very low entropy suggests idle fill, carrier gating, or repetitive telemetry");
    } else if (report.shannon_entropy_bits > 0.92) {
        report.notes.push_back("high entropy suggests compressed, encrypted, or scrambled framing");
    } else {
        report.notes.push_back("mid-range entropy is consistent with structured protocol traffic");
    }

    if (report.transition_density < 0.15) {
        report.notes.push_back("low transition density suggests strong run-length structure or unsliced clock bias");
    } else if (report.transition_density > 0.75) {
        report.notes.push_back("high transition density suggests whitening, Manchester-like coding, or noisy slicing");
    }

    if (!report.sync_candidates.empty()) {
        report.notes.push_back("repeated sync-like patterns were found with sliding correlation");
    }

    return report;
}

std::vector<BitstreamFramingHypothesis> UnknownSignalWorkbench::derive_framing_hypotheses(const std::vector<std::uint8_t>& bits) const {
    std::vector<BitstreamFramingHypothesis> hypotheses;
    for (int width : {1, 2, 4, 5, 6, 8, 10}) {
        if (static_cast<int>(bits.size()) < width * 4) {
            continue;
        }

        int aligned_transitions = 0;
        int unaligned_transitions = 0;
        for (std::size_t i = static_cast<std::size_t>(width); i < bits.size(); ++i) {
            if (bits[i] != bits[i - 1]) {
                if ((i % static_cast<std::size_t>(width)) == 0U) {
                    ++aligned_transitions;
                } else {
                    ++unaligned_transitions;
                }
            }
        }

        const double total = static_cast<double>(aligned_transitions + unaligned_transitions);
        if (total <= 0.0) {
            continue;
        }

        const double confidence = clamp01(0.5 + (static_cast<double>(aligned_transitions - unaligned_transitions) / total) * 0.5);
        if (confidence > 0.45) {
            hypotheses.push_back(BitstreamFramingHypothesis {
                width,
                confidence,
                confidence > 0.7 ? "boundary transitions cluster near a fixed symbol width" : "weak symbol boundary preference detected"
            });
        }
    }

    std::sort(hypotheses.begin(), hypotheses.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.confidence > rhs.confidence;
    });
    if (hypotheses.size() > 4) {
        hypotheses.resize(4);
    }
    return hypotheses;
}

std::vector<SyncWordCandidate> UnknownSignalWorkbench::search_sync_candidates(const std::vector<std::uint8_t>& bits) const {
    std::vector<SyncWordCandidate> candidates;
    for (int width : {8, 12, 16}) {
        if (static_cast<int>(bits.size()) < width * 3) {
            continue;
        }

        const std::uint32_t mask = width == 32 ? 0xFFFFFFFFU : ((1U << width) - 1U);
        std::vector<std::uint32_t> windows;
        windows.reserve(bits.size() - static_cast<std::size_t>(width) + 1U);
        std::uint32_t value = 0U;
        for (int i = 0; i < width; ++i) {
            value = (value << 1U) | (bits[static_cast<std::size_t>(i)] != 0U ? 1U : 0U);
        }
        windows.push_back(value);
        for (std::size_t i = static_cast<std::size_t>(width); i < bits.size(); ++i) {
            value = ((value << 1U) & mask) | (bits[i] != 0U ? 1U : 0U);
            windows.push_back(value);
        }

        std::vector<std::pair<std::uint32_t, int>> counts;
        for (auto sample : windows) {
            auto found = std::find_if(counts.begin(), counts.end(), [sample](const auto& entry) { return entry.first == sample; });
            if (found == counts.end()) {
                counts.emplace_back(sample, 1);
            } else {
                ++found->second;
            }
        }

        std::sort(counts.begin(), counts.end(), [](const auto& lhs, const auto& rhs) { return lhs.second > rhs.second; });
        const int max_candidates = std::min<int>(2, static_cast<int>(counts.size()));
        for (int i = 0; i < max_candidates; ++i) {
            const auto occurrences = counts[static_cast<std::size_t>(i)].second;
            if (occurrences < 3) {
                continue;
            }
            const double expected = static_cast<double>(windows.size()) / static_cast<double>(1U << std::min(width, 12));
            const double score = clamp01((static_cast<double>(occurrences) - expected) / std::max(1.0, expected * 8.0));
            candidates.push_back(SyncWordCandidate {
                pattern_to_string(counts[static_cast<std::size_t>(i)].first, width),
                score,
                occurrences
            });
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
        if (lhs.score == rhs.score) {
            return lhs.occurrences > rhs.occurrences;
        }
        return lhs.score > rhs.score;
    });
    if (candidates.size() > 5) {
        candidates.resize(5);
    }
    return candidates;
}

} // namespace sdr::platform::analysis
