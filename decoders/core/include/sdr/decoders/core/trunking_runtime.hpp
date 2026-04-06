#pragma once
#include "sdr/decoders/core/decoder_types.hpp"

#include <map>
#include <string>
#include <vector>

namespace sdr::decoders::core {

struct TrunkingActivityRow {
    std::string protocol;
    std::string talkgroup;
    std::string source_unit;
    std::string channel;
    std::size_t event_count{};
    std::string last_event_kind;
};

struct RadioActivityRow {
    std::string protocol;
    std::string radio_id;
    std::string last_talkgroup;
    std::string last_channel;
    std::size_t event_count{};
    std::string last_event_kind;
};

struct SiteEventRow {
    std::string protocol;
    std::string site_label;
    std::string event_kind;
    std::string detail;
};

struct FollowTransition {
    std::string protocol;
    std::string from_target;
    std::string to_target;
    std::string frequency_mhz;
    std::string reason;
};

struct TrunkingRuntimeSnapshot {
    std::map<std::string, std::string> latest_system;
    std::vector<TrunkingActivityRow> activity_rows;
    std::vector<RadioActivityRow> radio_activity_rows;
    std::vector<SiteEventRow> site_event_rows;
    std::vector<FollowTransition> follow_transitions;
};

[[nodiscard]] bool is_trunking_protocol(const DecoderArtifact& artifact);
[[nodiscard]] TrunkingRuntimeSnapshot build_trunking_runtime_snapshot(
    const std::vector<DecoderArtifact>& artifacts);

} // namespace sdr::decoders::core
