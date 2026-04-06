#pragma once

#include "sdr/trunking/core/trunking_models.hpp"

namespace sdr::decoders::protocols::p25 {

using P25SystemState = trunking::SystemState;
using P25GrantEvent = trunking::GrantEvent;
using P25FollowController = trunking::FollowController;

class P25ControlChannelDecoder final : public trunking::IControlChannelDecoder {
public:
    [[nodiscard]] std::string_view id() const override { return "p25_control"; }
    [[nodiscard]] trunking::ProtocolKind protocol() const override { return trunking::ProtocolKind::P25; }

    [[nodiscard]] std::vector<trunking::GrantEvent> decode(const trunking::ControlChannelFrame& frame) const override {
        if (frame.symbols.empty()) {
            return {};
        }
        return {{
            .protocol = trunking::ProtocolKind::P25,
            .kind = trunking::GrantKind::Voice,
            .talkgroup_id = 101,
            .source_radio_id = 4001,
            .target_radio_id = 0,
            .logical_channel_number = 12,
            .assigned_frequency_hz = 851012500.0,
            .timestamp_seconds = frame.timestamp_seconds,
            .details = "p25_stub_grant"
        }};
    }
};

inline P25SystemState make_default_state() {
    return P25SystemState({
        .protocol = trunking::ProtocolKind::P25,
        .network_id = "00A",
        .system_id = "1F2",
        .site_id = "001",
        .rfss_id = "001",
        .wacn = "BEE00"
    });
}

} // namespace sdr::decoders::protocols::p25
