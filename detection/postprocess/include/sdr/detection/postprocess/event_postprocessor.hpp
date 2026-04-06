#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sdr::detection::postprocess {

struct EventSuppressionConfig {
    std::size_t cooldown_frames {2};
    std::size_t frequency_merge_bins {2};
    float min_confidence {0.15f};
};

struct ProcessedDetectionSummary {
    std::vector<sdr::detection::core::DetectionEvent> accepted_events;
    std::size_t suppressed_events {0};
};

class EventPostprocessor {
public:
    explicit EventPostprocessor(EventSuppressionConfig config = {}) : config_(config) {}

    [[nodiscard]] ProcessedDetectionSummary process(
        std::vector<sdr::detection::core::DetectionEvent> events,
        std::uint64_t frame_index) {
        std::sort(events.begin(), events.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.bin_index != rhs.bin_index) {
                return lhs.bin_index < rhs.bin_index;
            }
            return lhs.confidence > rhs.confidence;
        });

        ProcessedDetectionSummary summary;
        for (const auto& event : events) {
            if (event.confidence < config_.min_confidence) {
                ++summary.suppressed_events;
                continue;
            }

            if (!summary.accepted_events.empty()) {
                auto& previous = summary.accepted_events.back();
                if (std::llabs(static_cast<long long>(previous.bin_index) - static_cast<long long>(event.bin_index)) <= static_cast<long long>(config_.frequency_merge_bins)) {
                    if (event.confidence > previous.confidence) {
                        previous = merge(previous, event);
                    } else {
                        previous = merge(event, previous);
                    }
                    continue;
                }
            }

            const auto key = cooldown_key(event);
            const auto it = cooldown_until_frame_.find(key);
            if (it != cooldown_until_frame_.end() && frame_index <= it->second) {
                ++summary.suppressed_events;
                continue;
            }

            cooldown_until_frame_[key] = frame_index + config_.cooldown_frames;
            summary.accepted_events.push_back(event);
        }
        return summary;
    }

private:
    static sdr::detection::core::DetectionEvent merge(
        const sdr::detection::core::DetectionEvent& weaker,
        const sdr::detection::core::DetectionEvent& stronger) {
        auto merged = stronger;
        merged.confidence = std::max(weaker.confidence, stronger.confidence);
        merged.snr_db = std::max(weaker.snr_db, stronger.snr_db);
        return merged;
    }

    [[nodiscard]] std::string cooldown_key(const sdr::detection::core::DetectionEvent& event) const {
        const auto bucket = event.bin_index / std::max<std::size_t>(1U, config_.frequency_merge_bins + 1U);
        return event.detector_id + ":" + std::to_string(bucket);
    }

    EventSuppressionConfig config_;
    std::unordered_map<std::string, std::uint64_t> cooldown_until_frame_;
};

} // namespace sdr::detection::postprocess
