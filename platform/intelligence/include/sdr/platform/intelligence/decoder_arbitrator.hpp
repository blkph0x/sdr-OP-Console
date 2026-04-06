#pragma once

#include "sdr/platform/intelligence/decoder_registry.hpp"

#include <optional>

namespace sdr::platform::intelligence {

struct ArbitrationDecision {
    std::optional<DecoderMatch> primary {};
    std::vector<DecoderMatch> fallbacks {};
    bool keep_locked {false};
    std::vector<std::string> notes {};
};

class DecoderArbitrator {
public:
    explicit DecoderArbitrator(const DecoderRegistry& registry);

    [[nodiscard]] ArbitrationDecision choose_decoder(const ClassifierResult& classification,
                                                     const std::optional<std::string>& current_decoder_id = std::nullopt) const;

private:
    const DecoderRegistry& registry_;
};

} // namespace sdr::platform::intelligence
