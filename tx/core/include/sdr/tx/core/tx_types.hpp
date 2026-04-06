#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::tx {

enum class TxPolicyMode {
    Disabled,
    DryRunOnly,
    Enabled
};

enum class TxJobState {
    Queued,
    Validated,
    Running,
    Completed,
    Rejected,
    Failed
};

struct TxCapability {
    bool supported{false};
    bool full_duplex{false};
    double min_frequency_hz{0.0};
    double max_frequency_hz{0.0};
    std::vector<double> supported_sample_rates;
};

struct TxWaveformMetadata {
    std::string waveform_id;
    std::string label;
    double center_frequency_hz{0.0};
    double sample_rate_sps{0.0};
    std::uint64_t sample_count{0};
};

struct TxReplayJob {
    std::string job_id;
    TxWaveformMetadata waveform;
    TxJobState state{TxJobState::Queued};
    bool validated{false};
    std::string validation_message;
};

struct TxTelemetrySnapshot {
    std::size_t queued_jobs{0};
    std::size_t completed_jobs{0};
    std::size_t rejected_jobs{0};
    TxPolicyMode policy_mode{TxPolicyMode::Disabled};
};

class ITxDeviceStream {
public:
    virtual ~ITxDeviceStream() = default;
    virtual std::string_view backend_name() const = 0;
    virtual TxCapability capability() const = 0;
};

} // namespace sdr::tx
