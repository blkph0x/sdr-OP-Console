#pragma once

#include "sdr/platform/intelligence/decoder_registry.hpp"

#include <vector>

namespace sdr::platform::intelligence {

class DecoderPluginHost {
public:
    void import_capabilities(DecoderRegistry& registry, std::vector<DecoderCapability> capabilities) const;
};

} // namespace sdr::platform::intelligence
