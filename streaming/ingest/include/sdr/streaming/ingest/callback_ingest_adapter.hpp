#pragma once
#include "sdr/streaming/core/stream_types.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include <cstdint>
#include <memory>
#include <optional>
#include <queue>
#include <vector>
namespace sdr::streaming::ingest {
class CallbackIngestAdapter {
public:
    CallbackIngestAdapter(std::size_t max_packets, platform::telemetry::TelemetryBus* bus): max_packets_(max_packets), bus_(bus) {}
    bool ingest_int16_interleaved(const std::vector<std::int16_t>& raw, std::uint64_t ts){ return ingest(raw, ts, 32768.f); }
    std::shared_ptr<core::StreamPacket> pop_packet(){ if(q_.empty()) return {}; auto p=q_.front(); q_.pop(); return p; }
    std::size_t dropped_packet_count() const noexcept { return dropped_; }
private:
    bool ingest(const std::vector<std::int16_t>& raw, std::uint64_t ts, float denom){ if(q_.size()>=max_packets_){ ++dropped_; if(bus_) bus_->publish("ingest.drop","callback_ingest_adapter","queue full"); return false;} auto p=std::make_shared<core::StreamPacket>(raw.size()/2); for(size_t i=0,j=0; i<raw.size()/2; ++i,j+=2){ p->samples.span()[i] = {raw[j]/denom, raw[j+1]/denom}; } p->metadata.sample_count=raw.size()/2; p->metadata.packet_sequence=++seq_; p->metadata.first_sample_timestamp=ts; p->metadata.last_sample_timestamp=ts + p->metadata.sample_count - 1; q_.push(p); if(bus_) bus_->publish("ingest.packet","callback_ingest_adapter","packet queued"); return true; }
    std::size_t max_packets_; platform::telemetry::TelemetryBus* bus_{}; std::queue<std::shared_ptr<core::StreamPacket>> q_; std::size_t dropped_{}; std::uint64_t seq_{};
};
}
