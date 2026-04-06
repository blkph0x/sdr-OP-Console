#include "sdr/platform/intelligence/decoder_plugin_host.hpp"

namespace sdr::platform::intelligence {
void DecoderPluginHost::import_capabilities(DecoderRegistry& registry, std::vector<DecoderCapability> capabilities) const {
    for (auto& capability : capabilities) {
        registry.register_decoder(std::move(capability));
    }
}

} // namespace sdr::platform::intelligence
