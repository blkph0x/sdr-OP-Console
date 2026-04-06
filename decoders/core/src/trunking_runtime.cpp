#include "sdr/decoders/core/trunking_runtime.hpp"

#include <algorithm>

namespace sdr::decoders::core {

namespace {
std::string meta_or(const DecoderArtifact& artifact, const std::string& key) {
    const auto it = artifact.metadata.find(key);
    return it == artifact.metadata.end() ? std::string{} : it->second;
}

std::string first_non_empty(const DecoderArtifact& artifact,
                            std::initializer_list<const char*> keys) {
    for (const char* key : keys) {
        const auto value = meta_or(artifact, key);
        if (!value.empty()) {
            return value;
        }
    }
    return {};
}

std::string site_label_for(const DecoderArtifact& artifact, const std::string& protocol) {
    if (protocol == "p25") {
        const auto system_id = meta_or(artifact, "system_id");
        const auto site_id = meta_or(artifact, "site_id");
        return "system=" + system_id + " site=" + site_id;
    }
    const auto network_id = meta_or(artifact, "network_id");
    const auto site_id = meta_or(artifact, "site_id");
    return "network=" + network_id + " site=" + site_id;
}
}

bool is_trunking_protocol(const DecoderArtifact& artifact) {
    const auto protocol = meta_or(artifact, "protocol");
    return protocol == "p25" || protocol == "connect_plus" || protocol == "capacity_max";
}

TrunkingRuntimeSnapshot build_trunking_runtime_snapshot(const std::vector<DecoderArtifact>& artifacts) {
    TrunkingRuntimeSnapshot snapshot{};
    std::map<std::string, std::string> previous_follow_target_by_protocol;

    for (const auto& artifact : artifacts) {
        if (!is_trunking_protocol(artifact) || !artifact.success) {
            continue;
        }

        const auto protocol = meta_or(artifact, "protocol");

        if (artifact.name.find("system summary") != std::string::npos) {
            for (const auto& [key, value] : artifact.metadata) {
                snapshot.latest_system[key] = value;
            }

            snapshot.site_event_rows.push_back(SiteEventRow{
                protocol,
                site_label_for(artifact, protocol),
                "system_summary",
                artifact.payload_preview,
            });
        }

        if (artifact.name.find("grant event") != std::string::npos) {
            const auto talkgroup = meta_or(artifact, "talkgroup");
            const auto source_unit = first_non_empty(artifact, {"source_unit", "source_radio"});
            const auto channel = first_non_empty(artifact, {"channel", "target_lcn", "target_channel"});
            const auto event_kind = first_non_empty(artifact, {"event_kind"});
            const auto normalized_event = event_kind.empty() ? "grant" : event_kind;

            auto activity_it = std::find_if(snapshot.activity_rows.begin(), snapshot.activity_rows.end(),
                                            [&](const TrunkingActivityRow& row) {
                                                return row.protocol == protocol && row.talkgroup == talkgroup &&
                                                       row.source_unit == source_unit && row.channel == channel;
                                            });
            if (activity_it == snapshot.activity_rows.end()) {
                snapshot.activity_rows.push_back(
                    TrunkingActivityRow{protocol, talkgroup, source_unit, channel, 1U, normalized_event});
            } else {
                activity_it->event_count += 1;
                activity_it->last_event_kind = normalized_event;
            }

            if (!source_unit.empty()) {
                auto radio_it = std::find_if(snapshot.radio_activity_rows.begin(), snapshot.radio_activity_rows.end(),
                                             [&](const RadioActivityRow& row) {
                                                 return row.protocol == protocol && row.radio_id == source_unit;
                                             });
                if (radio_it == snapshot.radio_activity_rows.end()) {
                    snapshot.radio_activity_rows.push_back(
                        RadioActivityRow{protocol, source_unit, talkgroup, channel, 1U, normalized_event});
                } else {
                    radio_it->event_count += 1;
                    radio_it->last_talkgroup = talkgroup;
                    radio_it->last_channel = channel;
                    radio_it->last_event_kind = normalized_event;
                }
            }

            snapshot.site_event_rows.push_back(SiteEventRow{
                protocol,
                site_label_for(artifact, protocol),
                normalized_event,
                artifact.payload_preview,
            });
        }

        if (artifact.name.find("follow recommendation") != std::string::npos) {
            const auto target = meta_or(artifact, "follow_target");
            const auto frequency = first_non_empty(artifact, {"follow_frequency_mhz", "follow_lcn", "follow_channel"});
            const auto previous = previous_follow_target_by_protocol[protocol];
            if (!target.empty() && previous != target) {
                snapshot.follow_transitions.push_back(
                    FollowTransition{protocol, previous, target, frequency,
                                     previous.empty() ? "initial_follow" : "target_change"});
                previous_follow_target_by_protocol[protocol] = target;
                snapshot.site_event_rows.push_back(SiteEventRow{
                    protocol,
                    site_label_for(artifact, protocol),
                    previous.empty() ? "initial_follow" : "target_change",
                    artifact.payload_preview,
                });
            }
        }
    }

    std::sort(snapshot.activity_rows.begin(), snapshot.activity_rows.end(),
              [](const TrunkingActivityRow& a, const TrunkingActivityRow& b) {
                  if (a.event_count != b.event_count) {
                      return a.event_count > b.event_count;
                  }
                  if (a.protocol != b.protocol) {
                      return a.protocol < b.protocol;
                  }
                  return a.talkgroup < b.talkgroup;
              });

    std::sort(snapshot.radio_activity_rows.begin(), snapshot.radio_activity_rows.end(),
              [](const RadioActivityRow& a, const RadioActivityRow& b) {
                  if (a.event_count != b.event_count) {
                      return a.event_count > b.event_count;
                  }
                  if (a.protocol != b.protocol) {
                      return a.protocol < b.protocol;
                  }
                  return a.radio_id < b.radio_id;
              });

    return snapshot;
}

} // namespace sdr::decoders::core
