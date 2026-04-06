#pragma once

#include "sdr/platform/intelligence/decoder_arbitrator.hpp"

namespace sdr::platform::intelligence {

class AutoLockPolicy {
public:
    [[nodiscard]] bool should_hold_lock(const ArbitrationDecision& decision,
                                        double current_decoder_confidence,
                                        double seconds_since_last_success) const;
};

} // namespace sdr::platform::intelligence
