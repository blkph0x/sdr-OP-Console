#pragma once

#include "sdr/platform/intelligence/signal_classifier.hpp"

#include <string>
#include <vector>

namespace sdr::platform::intelligence {

struct DecoderCapability {
    std::string decoder_id {};
    std::string display_name {};
    std::vector<ModulationFamily> supported_modulations {};
    std::vector<SignalDomain> supported_domains {};
    double min_bandwidth_hz {0.0};
    double max_bandwidth_hz {0.0};
    double min_symbol_rate {0.0};
    double max_symbol_rate {0.0};
    bool supports_burst {true};
    bool supports_continuous {true};
    bool produces_audio {false};
    double priority_bias {0.0};
};

struct DecoderMatch {
    std::string decoder_id {};
    std::string display_name {};
    double score {0.0};
    bool produces_audio {false};
    std::vector<std::string> rationale {};
};

class DecoderRegistry {
public:
    void register_decoder(DecoderCapability capability);
    void register_default_decoders();

    [[nodiscard]] std::vector<DecoderMatch> rank_matches(const ClassifierResult& classification) const;
    [[nodiscard]] const std::vector<DecoderCapability>& decoders() const noexcept;

private:
    std::vector<DecoderCapability> decoders_ {};
};

} // namespace sdr::platform::intelligence
