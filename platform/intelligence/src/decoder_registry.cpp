#include "sdr/platform/intelligence/decoder_registry.hpp"

#include <algorithm>
#include <sstream>

namespace sdr::platform::intelligence {

namespace {
[[nodiscard]] bool contains(const std::vector<ModulationFamily>& values, ModulationFamily value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

[[nodiscard]] bool contains(const std::vector<SignalDomain>& values, SignalDomain value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}
}

void DecoderRegistry::register_decoder(DecoderCapability capability) {
    decoders_.push_back(std::move(capability));
}

void DecoderRegistry::register_default_decoders() {
    if (!decoders_.empty()) {
        return;
    }

    register_decoder({"analog_nfm_voice", "Analog NFM Voice", {ModulationFamily::fm}, {SignalDomain::analog_voice}, 6000.0, 18000.0, 0.0, 0.0, true, true, true, 0.10});
    register_decoder({"analog_am_voice", "Analog AM Voice", {ModulationFamily::am}, {SignalDomain::analog_voice}, 5000.0, 25000.0, 0.0, 0.0, true, true, true, 0.08});
    register_decoder({"ssb_voice", "SSB Voice", {ModulationFamily::ssb}, {SignalDomain::analog_voice}, 1200.0, 5000.0, 0.0, 0.0, false, true, true, 0.09});
    register_decoder({"weather_apt", "Weather APT", {ModulationFamily::fm}, {SignalDomain::image}, 25000.0, 60000.0, 0.0, 0.0, false, true, false, 0.12});
    register_decoder({"packet_fsk", "Packet FSK", {ModulationFamily::fsk}, {SignalDomain::packet_data, SignalDomain::telemetry}, 2000.0, 30000.0, 300.0, 19200.0, true, true, false, 0.06});
    register_decoder({"control_fsk", "Control Channel FSK", {ModulationFamily::fsk}, {SignalDomain::control}, 6000.0, 20000.0, 1200.0, 9600.0, false, true, false, 0.15});
    register_decoder({"generic_psk", "Generic PSK", {ModulationFamily::psk}, {SignalDomain::packet_data, SignalDomain::telemetry}, 1000.0, 50000.0, 600.0, 48000.0, true, true, false, 0.04});
}

std::vector<DecoderMatch> DecoderRegistry::rank_matches(const ClassifierResult& classification) const {
    std::vector<DecoderMatch> matches;

    for (const auto& decoder : decoders_) {
        double score = decoder.priority_bias;
        std::vector<std::string> rationale;

        if (contains(decoder.supported_modulations, classification.modulation)) {
            score += 0.35;
            rationale.push_back("modulation match");
        }

        if (contains(decoder.supported_domains, classification.domain)) {
            score += 0.35;
            rationale.push_back("domain match");
        }

        if (classification.estimated_bandwidth_hz >= decoder.min_bandwidth_hz &&
            (decoder.max_bandwidth_hz <= 0.0 || classification.estimated_bandwidth_hz <= decoder.max_bandwidth_hz)) {
            score += 0.15;
            rationale.push_back("bandwidth in range");
        }

        const auto symbol_rate = classification.estimated_symbol_rate;
        if (symbol_rate <= 0.0 ||
            ((decoder.min_symbol_rate <= 0.0 || symbol_rate >= decoder.min_symbol_rate) &&
             (decoder.max_symbol_rate <= 0.0 || symbol_rate <= decoder.max_symbol_rate))) {
            score += 0.10;
            rationale.push_back("symbol-rate compatible");
        }

        score += 0.20 * classification.confidence;

        if (score > 0.25) {
            matches.push_back({decoder.decoder_id, decoder.display_name, score, decoder.produces_audio, rationale});
        }
    }

    std::sort(matches.begin(), matches.end(), [](const DecoderMatch& lhs, const DecoderMatch& rhs) {
        if (lhs.score == rhs.score) {
            return lhs.decoder_id < rhs.decoder_id;
        }
        return lhs.score > rhs.score;
    });

    return matches;
}

const std::vector<DecoderCapability>& DecoderRegistry::decoders() const noexcept {
    return decoders_;
}

} // namespace sdr::platform::intelligence
