#pragma once

#include "sdr/tx/core/tx_types.hpp"

#include <algorithm>
#include <sstream>

namespace sdr::tx {

class TxValidationPolicy {
public:
    explicit TxValidationPolicy(TxPolicyMode mode = TxPolicyMode::Disabled) : mode_(mode) {}

    void set_mode(TxPolicyMode mode) { mode_ = mode; }
    [[nodiscard]] TxPolicyMode mode() const noexcept { return mode_; }

    [[nodiscard]] TxReplayJob validate(const TxCapability& capability, TxReplayJob job) const {
        if (mode_ == TxPolicyMode::Disabled) {
            job.state = TxJobState::Rejected;
            job.validation_message = "TX disabled by policy";
            return job;
        }
        if (!capability.supported) {
            job.state = TxJobState::Rejected;
            job.validation_message = "Device does not support TX";
            return job;
        }
        if (job.waveform.sample_rate_sps <= 0.0 || job.waveform.center_frequency_hz <= 0.0 || job.waveform.sample_count == 0) {
            job.state = TxJobState::Rejected;
            job.validation_message = "Waveform metadata invalid";
            return job;
        }
        if (job.waveform.center_frequency_hz < capability.min_frequency_hz || job.waveform.center_frequency_hz > capability.max_frequency_hz) {
            job.state = TxJobState::Rejected;
            job.validation_message = "Frequency outside TX capability";
            return job;
        }
        if (!capability.supported_sample_rates.empty()) {
            const auto it = std::find(capability.supported_sample_rates.begin(), capability.supported_sample_rates.end(), job.waveform.sample_rate_sps);
            if (it == capability.supported_sample_rates.end()) {
                std::ostringstream oss;
                oss << "Unsupported sample rate: " << job.waveform.sample_rate_sps;
                job.state = TxJobState::Rejected;
                job.validation_message = oss.str();
                return job;
            }
        }

        job.validated = true;
        job.state = (mode_ == TxPolicyMode::DryRunOnly) ? TxJobState::Validated : TxJobState::Queued;
        job.validation_message = (mode_ == TxPolicyMode::DryRunOnly) ? "Validated in dry-run mode" : "Validated";
        return job;
    }

private:
    TxPolicyMode mode_;
};

} // namespace sdr::tx
