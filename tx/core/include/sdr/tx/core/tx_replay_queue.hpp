#pragma once

#include "sdr/tx/core/tx_policy.hpp"

#include <deque>

namespace sdr::tx {

class TxReplayQueue {
public:
    TxReplayQueue() = default;
    explicit TxReplayQueue(TxValidationPolicy policy) : policy_(policy) {}

    void set_policy(TxValidationPolicy policy) { policy_ = policy; }

    [[nodiscard]] TxReplayJob enqueue(const TxCapability& capability, TxReplayJob job) {
        auto validated = policy_.validate(capability, std::move(job));
        if (validated.state == TxJobState::Rejected) {
            ++rejected_jobs_;
            return validated;
        }
        queue_.push_back(validated);
        return validated;
    }

    [[nodiscard]] bool has_jobs() const noexcept { return !queue_.empty(); }

    [[nodiscard]] TxReplayJob pop_next() {
        auto job = queue_.front();
        queue_.pop_front();
        job.state = (policy_.mode() == TxPolicyMode::DryRunOnly) ? TxJobState::Completed : TxJobState::Running;
        ++completed_jobs_;
        return job;
    }

    [[nodiscard]] TxTelemetrySnapshot snapshot() const noexcept {
        return TxTelemetrySnapshot{queue_.size(), completed_jobs_, rejected_jobs_, policy_.mode()};
    }

private:
    TxValidationPolicy policy_;
    std::deque<TxReplayJob> queue_;
    std::size_t completed_jobs_{0};
    std::size_t rejected_jobs_{0};
};

} // namespace sdr::tx
