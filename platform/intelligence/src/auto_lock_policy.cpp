#include "sdr/platform/intelligence/auto_lock_policy.hpp"

namespace sdr::platform::intelligence {

bool AutoLockPolicy::should_hold_lock(const ArbitrationDecision& decision,
                                      double current_decoder_confidence,
                                      double seconds_since_last_success) const {
    if (!decision.primary.has_value()) {
        return false;
    }
    if (decision.keep_locked) {
        return true;
    }
    if (current_decoder_confidence >= 0.72 && seconds_since_last_success <= 4.0) {
        return true;
    }
    if (current_decoder_confidence < 0.45 && seconds_since_last_success > 8.0) {
        return false;
    }
    return decision.primary->score >= 0.68;
}

} // namespace sdr::platform::intelligence
