#include "sdr/platform/intelligence/external_decoder_bridge.hpp"

namespace sdr::platform::intelligence {
void ExternalDecoderBridge::register_adapter(ExternalDecoderAdapter adapter) {
    adapters_.push_back(std::move(adapter));
}

std::vector<ExternalDecoderAdapter> ExternalDecoderBridge::resolve_adapters(const DecoderMatch& match) const {
    std::vector<ExternalDecoderAdapter> resolved;
    for (const auto& adapter : adapters_) {
        for (const auto& decoder_id : adapter.supported_decoder_ids) {
            if (decoder_id == match.decoder_id) {
                resolved.push_back(adapter);
                break;
            }
        }
    }
    return resolved;
}

} // namespace sdr::platform::intelligence
