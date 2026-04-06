#include "sdr/platform/intelligence/decoder_arbitrator.hpp"

namespace sdr::platform::intelligence {

DecoderArbitrator::DecoderArbitrator(const DecoderRegistry& registry)
    : registry_(registry) {
}

ArbitrationDecision DecoderArbitrator::choose_decoder(const ClassifierResult& classification,
                                                      const std::optional<std::string>& current_decoder_id) const {
    ArbitrationDecision decision;
    auto ranked = registry_.rank_matches(classification);
    if (ranked.empty()) {
        decision.notes.push_back("no registered decoder met the arbitration threshold");
        return decision;
    }

    if (current_decoder_id.has_value()) {
        for (const auto& match : ranked) {
            if (match.decoder_id == *current_decoder_id && match.score >= 0.60) {
                decision.primary = match;
                decision.keep_locked = true;
                decision.notes.push_back("holding lock on current decoder due to stable score");
                break;
            }
        }
    }

    if (!decision.primary.has_value()) {
        decision.primary = ranked.front();
        decision.keep_locked = false;
        decision.notes.push_back("selected highest-ranked decoder candidate");
    }

    for (const auto& match : ranked) {
        if (!decision.primary.has_value() || match.decoder_id != decision.primary->decoder_id) {
            decision.fallbacks.push_back(match);
        }
    }

    if (classification.confidence < 0.50) {
        decision.notes.push_back("classification confidence is low, keep fallbacks armed");
    }

    return decision;
}

} // namespace sdr::platform::intelligence
