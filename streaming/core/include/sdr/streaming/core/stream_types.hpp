#pragma once
#include "sdr/dsp/core/complex_buffer.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

namespace sdr::streaming::core {

enum class StreamSessionState : std::uint32_t { created=0, device_open=1, streaming=2, stopped=3, error=4 };

struct StreamPacketMetadata {
    std::size_t sample_count{0};
    std::uint64_t first_sample_timestamp{0};
    std::uint64_t last_sample_timestamp{0};
    std::uint64_t packet_sequence{0};
    std::uint64_t dropped_samples{0};
    bool overflowed{false};
};

struct StreamPacket {
    sdr::dsp::core::ComplexBuffer samples;
    StreamPacketMetadata metadata;
    explicit StreamPacket(std::size_t n=0): samples(n) {}
};

struct StreamSnapshot {
    StreamSessionState state{StreamSessionState::created};
    std::string device_id{};
    std::uint64_t total_samples_read{0};
    std::uint64_t packet_count{0};
    std::uint64_t dropped_samples_total{0};
    std::uint64_t overflow_count{0};
    std::uint64_t last_hardware_timestamp{0};
    std::uint64_t restart_count{0};
    double center_frequency_hz{0};
    double sample_rate_sps{0};
    double bandwidth_hz{0};
};

struct StreamSessionConfig {
    std::string backend_name;
    double center_frequency_hz{100e6};
    double sample_rate_sps{2e6};
    double bandwidth_hz{1.5e6};
    std::size_t read_batch_size{4096};
};

struct StreamWatchdogPolicy {
    std::size_t max_consecutive_empty_reads{8};
    std::size_t max_restart_attempts{1};
};

struct StreamWatchdogStats {
    std::size_t consecutive_empty_reads{0};
    std::size_t restart_count{0};
    bool last_read_triggered_restart{false};
};

}
