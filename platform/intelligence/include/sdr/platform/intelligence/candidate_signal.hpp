#pragma once

#include <string>

namespace sdr::platform::intelligence {

enum class ModulationFamily {
    unknown,
    am,
    fm,
    ssb,
    cw,
    fsk,
    psk,
    ofdm
};

enum class SignalDomain {
    unknown,
    analog_voice,
    digital_voice,
    packet_data,
    image,
    telemetry,
    control
};

struct CandidateSignal {
    double center_frequency_hz {0.0};
    double bandwidth_hz {0.0};
    double estimated_symbol_rate {0.0};
    double snr_db {0.0};
    double duration_ms {0.0};
    double carrier_drift_hz_per_s {0.0};
    double occupancy_ratio {0.0};
    bool burst {false};
    bool likely_analog_audio {false};
    bool likely_framed_data {false};
    bool likely_image_lines {false};
    bool likely_control_channel {false};
    bool has_tone_structure {false};
    std::string band_hint {};
};

} // namespace sdr::platform::intelligence
