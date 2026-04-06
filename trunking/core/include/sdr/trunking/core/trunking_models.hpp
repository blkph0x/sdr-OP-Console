#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sdr::trunking {

enum class ProtocolKind {
    Unknown,
    P25,
    ConnectPlus,
    CapacityMax,
};

enum class GrantKind {
    Voice,
    Data,
    Control,
};

struct ChannelDescriptor {
    uint32_t logical_channel_number{0};
    double downlink_frequency_hz{0.0};
    double uplink_frequency_hz{0.0};
    double bandwidth_hz{0.0};
};

struct SystemIdentifier {
    ProtocolKind protocol{ProtocolKind::Unknown};
    std::string network_id;
    std::string system_id;
    std::string site_id;
    std::string rfss_id;
    std::string wacn;
};

struct TalkgroupActivity {
    uint32_t talkgroup_id{0};
    uint32_t source_radio_id{0};
    std::string label;
    double last_seen_seconds{0.0};
};

struct GrantEvent {
    ProtocolKind protocol{ProtocolKind::Unknown};
    GrantKind kind{GrantKind::Voice};
    uint32_t talkgroup_id{0};
    uint32_t source_radio_id{0};
    uint32_t target_radio_id{0};
    uint32_t logical_channel_number{0};
    double assigned_frequency_hz{0.0};
    double timestamp_seconds{0.0};
    std::string details;
};

struct ChannelFollowPlan {
    bool valid{false};
    double target_frequency_hz{0.0};
    uint32_t logical_channel_number{0};
    uint32_t talkgroup_id{0};
    std::string reason;
};

struct ControlChannelFrame {
    ProtocolKind protocol{ProtocolKind::Unknown};
    double timestamp_seconds{0.0};
    std::vector<uint8_t> symbols;
};

struct TrunkingArtifact {
    std::string name;
    std::string payload_preview;
};

class IControlChannelDecoder {
public:
    virtual ~IControlChannelDecoder() = default;
    [[nodiscard]] virtual std::string_view id() const = 0;
    [[nodiscard]] virtual ProtocolKind protocol() const = 0;
    virtual std::vector<GrantEvent> decode(const ControlChannelFrame& frame) const = 0;
};

class SystemState {
public:
    explicit SystemState(SystemIdentifier identifier = {}) : identifier_(std::move(identifier)) {}

    void set_identifier(SystemIdentifier identifier) { identifier_ = std::move(identifier); }

    [[nodiscard]] const SystemIdentifier& identifier() const { return identifier_; }

    void upsert_channel(ChannelDescriptor descriptor) {
        channels_[descriptor.logical_channel_number] = std::move(descriptor);
    }

    [[nodiscard]] std::optional<ChannelDescriptor> channel(uint32_t logical_channel_number) const {
        if (const auto it = channels_.find(logical_channel_number); it != channels_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    void apply_grant(const GrantEvent& grant) {
        TalkgroupActivity activity{};
        activity.talkgroup_id = grant.talkgroup_id;
        activity.source_radio_id = grant.source_radio_id;
        activity.last_seen_seconds = grant.timestamp_seconds;
        talkgroups_[grant.talkgroup_id] = activity;
        grant_history_.push_back(grant);
    }

    [[nodiscard]] std::vector<GrantEvent> grant_history() const { return grant_history_; }

    [[nodiscard]] std::vector<TalkgroupActivity> talkgroups() const {
        std::vector<TalkgroupActivity> result;
        result.reserve(talkgroups_.size());
        for (const auto& [_, value] : talkgroups_) {
            result.push_back(value);
        }
        return result;
    }

private:
    SystemIdentifier identifier_{};
    std::unordered_map<uint32_t, ChannelDescriptor> channels_{};
    std::unordered_map<uint32_t, TalkgroupActivity> talkgroups_{};
    std::vector<GrantEvent> grant_history_{};
};

class FollowController {
public:
    [[nodiscard]] ChannelFollowPlan follow_latest(const SystemState& state) const {
        const auto history = state.grant_history();
        if (history.empty()) {
            return {};
        }
        const auto& grant = history.back();
        ChannelFollowPlan plan{};
        plan.valid = true;
        plan.target_frequency_hz = grant.assigned_frequency_hz;
        plan.logical_channel_number = grant.logical_channel_number;
        plan.talkgroup_id = grant.talkgroup_id;
        plan.reason = "latest_grant";
        return plan;
    }
};

inline TrunkingArtifact summarize_grant(const GrantEvent& grant) {
    return TrunkingArtifact{
        .name = "grant_event",
        .payload_preview = "tg=" + std::to_string(grant.talkgroup_id) +
                           " lcn=" + std::to_string(grant.logical_channel_number) +
                           " freq=" + std::to_string(static_cast<long long>(grant.assigned_frequency_hz))
    };
}

} // namespace sdr::trunking
