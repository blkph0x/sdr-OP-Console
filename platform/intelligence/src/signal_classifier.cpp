#include "sdr/platform/intelligence/signal_classifier.hpp"

#include <algorithm>

namespace sdr::platform::intelligence {

namespace {
[[nodiscard]] double clamp01(double value) {
    return std::clamp(value, 0.0, 1.0);
}
}

ClassifierResult SignalClassifier::classify(const CandidateSignal& signal) const {
    ClassifierResult result;
    result.estimated_bandwidth_hz = signal.bandwidth_hz;
    result.estimated_symbol_rate = signal.estimated_symbol_rate;
    result.burst_likelihood = signal.burst ? 0.85 : 0.15;
    result.continuous_likelihood = signal.burst ? 0.15 : 0.85;

    const auto normalized_snr = clamp01((signal.snr_db + 5.0) / 30.0);
    result.analog_likelihood = clamp01(signal.likely_analog_audio ? 0.75 : 0.15);
    result.digital_likelihood = clamp01((signal.likely_framed_data ? 0.4 : 0.1) +
                                        (signal.likely_control_channel ? 0.25 : 0.0) +
                                        (signal.likely_image_lines ? 0.1 : 0.0) +
                                        (signal.has_tone_structure ? 0.05 : 0.0) +
                                        (signal.estimated_symbol_rate > 0.0 ? 0.2 : 0.0));

    if (signal.likely_image_lines) {
        result.domain = SignalDomain::image;
        result.modulation = ModulationFamily::fm;
        result.confidence = clamp01(0.55 + normalized_snr * 0.25 + (signal.bandwidth_hz >= 30000.0 ? 0.15 : 0.0));
        result.reasons.push_back("line-sync energy suggests image product");
    } else if (signal.likely_control_channel) {
        result.domain = SignalDomain::control;
        result.modulation = ModulationFamily::fsk;
        result.confidence = clamp01(0.55 + normalized_snr * 0.2 + (signal.burst ? 0.0 : 0.1));
        result.reasons.push_back("stable framed structure suggests control channel");
    } else if (signal.likely_framed_data) {
        result.domain = signal.burst ? SignalDomain::telemetry : SignalDomain::packet_data;
        result.modulation = signal.estimated_symbol_rate > 6000.0 ? ModulationFamily::psk : ModulationFamily::fsk;
        result.confidence = clamp01(0.5 + normalized_snr * 0.2 + (signal.estimated_symbol_rate > 0.0 ? 0.15 : 0.0));
        result.reasons.push_back("framing indicators suggest structured digital data");
    } else if (signal.likely_analog_audio) {
        result.domain = SignalDomain::analog_voice;
        if (signal.bandwidth_hz < 4000.0) {
            result.modulation = ModulationFamily::ssb;
            result.reasons.push_back("narrow audio-like bandwidth suggests SSB");
        } else if (signal.bandwidth_hz < 18000.0) {
            result.modulation = ModulationFamily::fm;
            result.reasons.push_back("voice-bandwidth energy suggests narrow FM");
        } else {
            result.modulation = ModulationFamily::am;
            result.reasons.push_back("wide analog envelope suggests AM audio");
        }
        result.confidence = clamp01(0.52 + normalized_snr * 0.25 + (signal.has_tone_structure ? 0.1 : 0.0));
    } else {
        result.domain = signal.burst ? SignalDomain::telemetry : SignalDomain::unknown;
        result.modulation = signal.estimated_symbol_rate > 10000.0 ? ModulationFamily::ofdm : ModulationFamily::unknown;
        result.confidence = clamp01(0.25 + normalized_snr * 0.15 + (signal.bandwidth_hz > 100000.0 ? 0.15 : 0.0));
        result.reasons.push_back("signal requires additional analysis");
    }

    if (signal.carrier_drift_hz_per_s > 150.0) {
        result.reasons.push_back("elevated carrier drift indicates retune margin may be required");
        result.confidence = clamp01(result.confidence - 0.05);
    }

    return result;
}

const char* to_string(ModulationFamily family) {
    switch (family) {
    case ModulationFamily::am: return "AM";
    case ModulationFamily::fm: return "FM";
    case ModulationFamily::ssb: return "SSB";
    case ModulationFamily::cw: return "CW";
    case ModulationFamily::fsk: return "FSK";
    case ModulationFamily::psk: return "PSK";
    case ModulationFamily::ofdm: return "OFDM";
    case ModulationFamily::unknown:
    default: return "Unknown";
    }
}

const char* to_string(SignalDomain domain) {
    switch (domain) {
    case SignalDomain::analog_voice: return "AnalogVoice";
    case SignalDomain::digital_voice: return "DigitalVoice";
    case SignalDomain::packet_data: return "PacketData";
    case SignalDomain::image: return "Image";
    case SignalDomain::telemetry: return "Telemetry";
    case SignalDomain::control: return "Control";
    case SignalDomain::unknown:
    default: return "Unknown";
    }
}

} // namespace sdr::platform::intelligence
