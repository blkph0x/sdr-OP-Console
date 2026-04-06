#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace sdr::scanning::core {

struct ScanRange {
    double start_hz {0.0};
    double stop_hz {0.0};
    double step_hz {0.0};
    std::size_t dwell_frames {1};
};

struct ScanTarget {
    double center_frequency_hz {0.0};
    std::size_t dwell_frames {1};
};

class ScanScheduler {
public:
    void add_range(const ScanRange& range) {
        ranges_.push_back(range);
        rebuild_plan();
    }

    [[nodiscard]] bool empty() const noexcept { return plan_.empty(); }

    [[nodiscard]] ScanTarget next() {
        if (plan_.empty()) {
            return {};
        }

        auto best_index = cursor_ % plan_.size();
        if (!activity_scores_.empty()) {
            double best_score = -1.0;
            for (std::size_t i = 0; i < plan_.size(); ++i) {
                const auto frequency = plan_[i].center_frequency_hz;
                const auto score_it = activity_scores_.find(bucket_key(frequency));
                const auto score = score_it == activity_scores_.end() ? 0.0 : score_it->second;
                if (score > best_score) {
                    best_score = score;
                    best_index = i;
                }
            }
        }
        cursor_ = (best_index + 1U) % plan_.size();
        return plan_[best_index];
    }

    void note_activity(const std::vector<sdr::detection::core::DetectionEvent>& events) {
        for (const auto& event : events) {
            activity_scores_[bucket_key(event.absolute_frequency_hz)] += std::max(1.0f, event.confidence);
        }
        for (auto& [_, score] : activity_scores_) {
            score *= 0.95;
        }
    }

    [[nodiscard]] std::vector<ScanTarget> plan() const { return plan_; }

private:
    void rebuild_plan() {
        plan_.clear();
        for (const auto& range : ranges_) {
            if (range.step_hz <= 0.0 || range.stop_hz < range.start_hz) {
                continue;
            }
            for (double frequency = range.start_hz; frequency <= range.stop_hz + (range.step_hz * 0.5); frequency += range.step_hz) {
                plan_.push_back({.center_frequency_hz = frequency, .dwell_frames = range.dwell_frames});
            }
        }
        std::sort(plan_.begin(), plan_.end(), [](const auto& lhs, const auto& rhs) {
            return lhs.center_frequency_hz < rhs.center_frequency_hz;
        });
    }

    static long long bucket_key(double frequency_hz) {
        return static_cast<long long>(std::llround(frequency_hz / 1000.0));
    }

    std::vector<ScanRange> ranges_;
    std::vector<ScanTarget> plan_;
    std::map<long long, double> activity_scores_;
    std::size_t cursor_ {0};
};

} // namespace sdr::scanning::core
