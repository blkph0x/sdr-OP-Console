#include "sdr/decoders/interop/trunking_c_api.hpp"

#include "sdr/decoders/core/trunking_runtime.hpp"
#include "sdr/decoders/core/decoder_types.hpp"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace {
using namespace sdr::decoders::core;

thread_local std::string g_last_error;
TrunkingRuntimeSnapshot g_snapshot;

void set_error(std::string message) { g_last_error = std::move(message); }

bool validate_header(const SdrStructHeaderC& header, std::size_t expected_size) {
    return header.abi_version == SDR_TRUNKING_BRIDGE_ABI_VERSION && header.struct_size == expected_size;
}

template <typename T>
bool validate_array(const T* rows, std::size_t capacity) {
    if (capacity == 0) {
        return true;
    }
    if (rows == nullptr) {
        set_error("output buffer is null");
        return false;
    }
    return validate_header(rows[0].header, sizeof(T));
}

void copy_string(const std::string& value, char* out, std::size_t size) {
    if (size == 0) return;
    std::strncpy(out, value.c_str(), size - 1);
    out[size - 1] = '\0';
}

std::string latest_system_protocol() {
    auto it = g_snapshot.latest_system.find("protocol");
    return it == g_snapshot.latest_system.end() ? std::string{} : it->second;
}

std::string latest_system_site_label() {
    auto it = g_snapshot.latest_system.find("site_id");
    auto protocol = latest_system_protocol();
    if (protocol == "p25") {
        return "system=" + g_snapshot.latest_system["system_id"] + " site=" + (it == g_snapshot.latest_system.end() ? "" : it->second);
    }
    return "network=" + g_snapshot.latest_system["network_id"] + " site=" + (it == g_snapshot.latest_system.end() ? "" : it->second);
}
}

extern "C" {

const char* sdr_trunking_bridge_last_error_message() {
    return g_last_error.c_str();
}

int sdr_trunking_build_demo_snapshot() {
    using namespace sdr::decoders::core;
    std::vector<DecoderArtifact> artifacts;
    DecoderArtifact system{};
    system.decoder_id = "p25";
    system.name = "system summary";
    system.payload_preview = "P25 system demo";
    system.success = true;
    system.metadata = {{"protocol", "p25"}, {"system_id", "1A2"}, {"site_id", "7"}};
    artifacts.push_back(system);

    DecoderArtifact grant{};
    grant.decoder_id = "p25";
    grant.name = "grant event";
    grant.payload_preview = "TG 3101 voice grant";
    grant.success = true;
    grant.metadata = {{"protocol", "p25"}, {"system_id", "1A2"}, {"site_id", "7"},
                      {"talkgroup", "3101"}, {"source_unit", "22045"}, {"channel", "851.0125"},
                      {"event_kind", "voice_grant"}};
    artifacts.push_back(grant);

    DecoderArtifact follow{};
    follow.decoder_id = "p25";
    follow.name = "follow recommendation";
    follow.payload_preview = "Follow TG 3101";
    follow.success = true;
    follow.metadata = {{"protocol", "p25"}, {"system_id", "1A2"}, {"site_id", "7"},
                       {"follow_target", "TG 3101"}, {"follow_frequency_mhz", "851.0125"}};
    artifacts.push_back(follow);

    g_snapshot = build_trunking_runtime_snapshot(artifacts);
    g_snapshot.latest_system["protocol"] = "p25";
    return SDR_TRUNKING_BRIDGE_OK;
}

int sdr_trunking_copy_system_summary(
    const SdrTrunkingSystemSummaryC* out_summary,
    std::size_t summary_capacity,
    std::size_t* out_count) {
    if (out_count == nullptr) {
        set_error("out_count is null");
        return SDR_TRUNKING_BRIDGE_INVALID_ARGUMENT;
    }
    *out_count = g_snapshot.latest_system.empty() ? 0U : 1U;
    if (*out_count == 0 || summary_capacity == 0) {
        return SDR_TRUNKING_BRIDGE_OK;
    }
    if (!validate_array(out_summary, summary_capacity)) {
        set_error("invalid system summary output buffer header");
        return SDR_TRUNKING_BRIDGE_ABI_MISMATCH;
    }
    auto* writable = const_cast<SdrTrunkingSystemSummaryC*>(out_summary);
    copy_string(latest_system_protocol(), writable[0].protocol, sizeof(writable[0].protocol));
    copy_string(g_snapshot.latest_system["system_id"].empty() ? g_snapshot.latest_system["network_id"] : g_snapshot.latest_system["system_id"], writable[0].system_label, sizeof(writable[0].system_label));
    copy_string(latest_system_site_label(), writable[0].site_label, sizeof(writable[0].site_label));
    copy_string("latest trunking system summary", writable[0].detail, sizeof(writable[0].detail));
    return SDR_TRUNKING_BRIDGE_OK;
}

int sdr_trunking_copy_activity_rows(
    const SdrTrunkingActivityRowC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count) {
    if (out_count == nullptr) {
        set_error("out_count is null");
        return SDR_TRUNKING_BRIDGE_INVALID_ARGUMENT;
    }
    *out_count = g_snapshot.activity_rows.size();
    if (row_capacity == 0 || *out_count == 0) {
        return SDR_TRUNKING_BRIDGE_OK;
    }
    if (!validate_array(out_rows, row_capacity)) {
        set_error("invalid activity output buffer header");
        return SDR_TRUNKING_BRIDGE_ABI_MISMATCH;
    }
    auto* writable = const_cast<SdrTrunkingActivityRowC*>(out_rows);
    const auto n = std::min(row_capacity, g_snapshot.activity_rows.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto& row = g_snapshot.activity_rows[i];
        copy_string(row.protocol, writable[i].protocol, sizeof(writable[i].protocol));
        copy_string(row.talkgroup, writable[i].talkgroup, sizeof(writable[i].talkgroup));
        copy_string(row.source_unit, writable[i].source_unit, sizeof(writable[i].source_unit));
        copy_string(row.channel, writable[i].channel, sizeof(writable[i].channel));
        writable[i].event_count = static_cast<std::uint32_t>(row.event_count);
        copy_string(row.last_event_kind, writable[i].last_event_kind, sizeof(writable[i].last_event_kind));
    }
    return SDR_TRUNKING_BRIDGE_OK;
}

int sdr_trunking_copy_radio_activity_rows(
    const SdrRadioActivityRowC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count) {
    if (out_count == nullptr) {
        set_error("out_count is null");
        return SDR_TRUNKING_BRIDGE_INVALID_ARGUMENT;
    }
    *out_count = g_snapshot.radio_activity_rows.size();
    if (row_capacity == 0 || *out_count == 0) {
        return SDR_TRUNKING_BRIDGE_OK;
    }
    if (!validate_array(out_rows, row_capacity)) {
        set_error("invalid radio activity output buffer header");
        return SDR_TRUNKING_BRIDGE_ABI_MISMATCH;
    }
    auto* writable = const_cast<SdrRadioActivityRowC*>(out_rows);
    const auto n = std::min(row_capacity, g_snapshot.radio_activity_rows.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto& row = g_snapshot.radio_activity_rows[i];
        copy_string(row.protocol, writable[i].protocol, sizeof(writable[i].protocol));
        copy_string(row.radio_id, writable[i].radio_id, sizeof(writable[i].radio_id));
        copy_string(row.last_talkgroup, writable[i].last_talkgroup, sizeof(writable[i].last_talkgroup));
        copy_string(row.last_channel, writable[i].last_channel, sizeof(writable[i].last_channel));
        writable[i].event_count = static_cast<std::uint32_t>(row.event_count);
        copy_string(row.last_event_kind, writable[i].last_event_kind, sizeof(writable[i].last_event_kind));
    }
    return SDR_TRUNKING_BRIDGE_OK;
}

int sdr_trunking_copy_follow_transitions(
    const SdrTrunkingFollowTransitionC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count) {
    if (out_count == nullptr) {
        set_error("out_count is null");
        return SDR_TRUNKING_BRIDGE_INVALID_ARGUMENT;
    }
    *out_count = g_snapshot.follow_transitions.size();
    if (row_capacity == 0 || *out_count == 0) {
        return SDR_TRUNKING_BRIDGE_OK;
    }
    if (!validate_array(out_rows, row_capacity)) {
        set_error("invalid follow transition output buffer header");
        return SDR_TRUNKING_BRIDGE_ABI_MISMATCH;
    }
    auto* writable = const_cast<SdrTrunkingFollowTransitionC*>(out_rows);
    const auto n = std::min(row_capacity, g_snapshot.follow_transitions.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto& row = g_snapshot.follow_transitions[i];
        copy_string(row.protocol, writable[i].protocol, sizeof(writable[i].protocol));
        copy_string(row.from_target, writable[i].from_target, sizeof(writable[i].from_target));
        copy_string(row.to_target, writable[i].to_target, sizeof(writable[i].to_target));
        copy_string(row.frequency_mhz, writable[i].frequency_mhz, sizeof(writable[i].frequency_mhz));
        copy_string(row.reason, writable[i].reason, sizeof(writable[i].reason));
    }
    return SDR_TRUNKING_BRIDGE_OK;
}

}
