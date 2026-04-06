#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::identification {

struct SignalCandidateFeatures {
    double bandwidth_hz{0.0};
    double snr_db{0.0};
    double duration_s{0.0};
    double spectral_entropy{0.0};
    double kurtosis{0.0};
    bool image_like_lines{false};
    bool repetitive_bursts{false};
    bool audio_demod_candidate{false};
};

struct SignalIdentificationResult {
    std::string label;
    double confidence{0.0};
    bool ambiguous{false};
    std::vector<std::string> secondary_labels;
};

class ISignalIdentifier {
public:
    virtual ~ISignalIdentifier() = default;
    virtual std::string_view id() const = 0;
    virtual SignalIdentificationResult identify(const SignalCandidateFeatures& features) const = 0;
};

class HeuristicSignalIdentifier final : public ISignalIdentifier {
public:
    [[nodiscard]] std::string_view id() const override { return "heuristic_default"; }

    [[nodiscard]] SignalIdentificationResult identify(const SignalCandidateFeatures& f) const override {
        SignalIdentificationResult result{};
        if (f.image_like_lines && f.bandwidth_hz > 20000.0) {
            result.label = "weather_satellite_image_candidate";
            result.confidence = 0.82;
            result.secondary_labels = {"sstv_candidate", "telemetry_candidate"};
            result.ambiguous = true;
            return result;
        }
        if (f.audio_demod_candidate && f.bandwidth_hz >= 120000.0) {
            result.label = "wideband_fm_candidate";
            result.confidence = 0.78;
            return result;
        }
        if (f.audio_demod_candidate && f.bandwidth_hz > 8000.0 && f.bandwidth_hz < 25000.0) {
            result.label = "narrowband_fm_candidate";
            result.confidence = 0.75;
            result.secondary_labels = {"analog_voice_candidate"};
            result.ambiguous = true;
            return result;
        }
        if (f.repetitive_bursts && f.spectral_entropy > 0.7) {
            result.label = "digital_burst_candidate";
            result.confidence = 0.72;
            result.secondary_labels = {"pager_like_candidate", "telemetry_beacon_candidate"};
            result.ambiguous = true;
            return result;
        }
        if (f.bandwidth_hz < 6000.0 && f.snr_db > 8.0) {
            result.label = "fsk_afsk_candidate";
            result.confidence = 0.64;
            return result;
        }
        result.label = "unknown_signal_candidate";
        result.confidence = 0.25;
        result.ambiguous = true;
        return result;
    }
};

} // namespace sdr::identification
