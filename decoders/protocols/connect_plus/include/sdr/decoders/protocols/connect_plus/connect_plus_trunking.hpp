#pragma once

#include "sdr/trunking/core/trunking_models.hpp"

namespace sdr::decoders::protocols::connect_plus {

using ConnectPlusSystemState = trunking::SystemState;
using ConnectPlusGrantEvent = trunking::GrantEvent;
using ConnectPlusFollowController = trunking::FollowController;

class ConnectPlusControlDecoder final : public trunking::IControlChannelDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "connect_plus_control"; }
    [[nodiscard]] trunking::ProtocolKind protocol() const override { return trunking::ProtocolKind::ConnectPlus; }

    [[nodiscard]] std::vector<trunking::GrantEvent> decode(const trunking::ControlChannelFrame& frame) const override {
        if (frame.symbols.empty()) {
            return {};
        }
        return {{
            .protocol = trunking::ProtocolKind::ConnectPlus,
            .kind = trunking::GrantKind::Voice,
            .talkgroup_id = 2201,
            .source_radio_id = 71123,
            .target_radio_id = 0,
            .logical_channel_number = 7,
            .assigned_frequency_hz = 461112500.0,
            .timestamp_seconds = frame.timestamp_seconds,
            .details = "connect_plus_stub_grant"
        }};
    }
};

inline ConnectPlusSystemState make_default_state() {
    return ConnectPlusSystemState({
        .protocol = trunking::ProtocolKind::ConnectPlus,
        .network_id = "cp-network-1",
        .system_id = "cp-system-1",
        .site_id = "cp-site-1",
        .rfss_id = "",
        .wacn = ""
    });
}

} // namespace sdr::decoders::protocols::connect_plus
