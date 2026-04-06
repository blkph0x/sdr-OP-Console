#pragma once

#include "sdr/detection/core/detector_types.hpp"
#include "sdr/recording/core/iq_recording_writer.hpp"
#include "sdr/streaming/core/stream_types.hpp"

#include <deque>
#include <utility>
#include <vector>

namespace sdr::recording::triggers {

struct TriggerRecorderConfig {
    std::size_t pre_trigger_packets {4};
    std::size_t post_trigger_packets {2};
};

class TriggeredRecorder {
public:
    TriggeredRecorder(sdr::recording::core::IqRecordingWriter& writer, TriggerRecorderConfig config)
        : writer_(writer), config_(config) {}

    void push_packet(const sdr::streaming::core::StreamPacket& packet) {
        ring_.push_back(packet);
        while (ring_.size() > config_.pre_trigger_packets) {
            ring_.pop_front();
        }

        if (armed_post_trigger_packets_ > 0U) {
            writer_.append_packet(packet);
            --armed_post_trigger_packets_;
        }
    }

    void on_events(const std::vector<sdr::detection::core::DetectionEvent>& events) {
        if (events.empty()) {
            return;
        }
        if (!triggered_) {
            for (const auto& packet : ring_) {
                writer_.append_packet(packet);
            }
            triggered_ = true;
        }
        armed_post_trigger_packets_ = config_.post_trigger_packets;
    }

    void finalize() {
        writer_.flush_manifest();
    }

    [[nodiscard]] bool triggered() const noexcept { return triggered_; }

private:
    sdr::recording::core::IqRecordingWriter& writer_;
    TriggerRecorderConfig config_;
    std::deque<sdr::streaming::core::StreamPacket> ring_;
    std::size_t armed_post_trigger_packets_ {0};
    bool triggered_ {false};
};

} // namespace sdr::recording::triggers
