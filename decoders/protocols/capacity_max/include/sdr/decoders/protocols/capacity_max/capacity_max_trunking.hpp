#pragma once

#include "sdr/trunking/core/trunking_models.hpp"

namespace sdr::decoders::protocols::capacity_max {

using CapacityMaxSystemState = trunking::SystemState;
using CapacityMaxGrantEvent = trunking::GrantEvent;
using CapacityMaxFollowController = trunking::FollowController;

class CapacityMaxControlDecoder final : public trunking::IControlChannelDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "capacity_max_control"; }
    [[nodiscard]] trunking::ProtocolKind protocol() const override { return trunking::ProtocolKind::CapacityMax; }

    [[nodiscard]] std::vector<trunking::GrantEvent> decode(const trunking::ControlChannelFrame& frame) const override {
        if (frame.symbols.empty()) {
            return {};
        }
        return {{
            .protocol = trunking::ProtocolKind::CapacityMax,
            .kind = trunking::GrantKind::Voice,
            .talkgroup_id = 3305,
            .source_radio_id = 88001,
            .target_radio_id = 0,
            .logical_channel_number = 19,
            .assigned_frequency_hz = 463787500.0,
            .timestamp_seconds = frame.timestamp_seconds,
            .details = "capacity_max_stub_grant"
        }};
    }
};

inline CapacityMaxSystemState make_default_state() {
    return CapacityMaxSystemState({
        .protocol = trunking::ProtocolKind::CapacityMax,
        .network_id = "cm-network-1",
        .system_id = "cm-system-1",
        .site_id = "cm-site-1",
        .rfss_id = "",
        .wacn = ""
    });
}

} // namespace sdr::decoders::protocols::capacity_max
