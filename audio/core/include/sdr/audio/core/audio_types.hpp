#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sdr::audio::core {

enum class Direction : uint32_t {
    Output = 0,
    Input = 1
};

enum class SampleFormat : uint32_t {
    Float32 = 0,
    Int16 = 1
};

enum class ProgramKind : uint32_t {
    AM = 0,
    NFM = 1,
    WFM = 2,
    Voice = 3
};

struct DeviceCapability {
    std::string id;
    std::string name;
    Direction direction{Direction::Output};
    bool is_default{false};
    bool is_virtual{false};
    std::vector<uint32_t> supported_sample_rates;
    uint32_t channels{2};
};

struct PcmFrameBlock {
    SampleFormat format{SampleFormat::Float32};
    uint32_t sample_rate{48000};
    uint32_t channels{1};
    std::vector<float> float_samples;
};

struct AudioHealthSnapshot {
    bool started{false};
    bool device_lost{false};
    uint64_t pushed_frames{0};
    uint64_t rendered_frames{0};
    uint64_t dropped_frames{0};
    uint64_t underruns{0};
    uint64_t overruns{0};
    float level_peak{0.0f};
    float level_rms{0.0f};
};

} // namespace sdr::audio::core
