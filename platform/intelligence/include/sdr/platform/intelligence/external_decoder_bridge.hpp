#pragma once

#include "sdr/platform/intelligence/decoder_registry.hpp"

#include <string>
#include <vector>

namespace sdr::platform::intelligence {

struct ExternalDecoderAdapter {
    std::string adapter_id {};
    std::string launch_command {};
    std::vector<std::string> supported_decoder_ids {};
};

class ExternalDecoderBridge {
public:
    void register_adapter(ExternalDecoderAdapter adapter);
    [[nodiscard]] std::vector<ExternalDecoderAdapter> resolve_adapters(const DecoderMatch& match) const;

private:
    std::vector<ExternalDecoderAdapter> adapters_ {};
};

} // namespace sdr::platform::intelligence
