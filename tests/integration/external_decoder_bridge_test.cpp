#include "sdr/platform/intelligence/decoder_plugin_host.hpp"
#include "sdr/platform/intelligence/external_decoder_bridge.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform::intelligence;

int main() {
    DecoderRegistry registry;
    DecoderPluginHost plugin_host;
    plugin_host.import_capabilities(registry, {{"ext-js8", "JS8Call", {ModulationFamily::fsk}, {SignalDomain::packet_data}, 0.0, 5000.0, 0.0, 100.0, true, true, false, 1.0}});

    ExternalDecoderBridge bridge;
    bridge.register_adapter({"js8call", "js8call --headless", {"ext-js8"}});

    const auto ranked = registry.rank_matches({ModulationFamily::fsk, SignalDomain::packet_data, 0.8, 0.1, 0.9, 0.8, 0.2, 3000.0, 50.0, {"packet"}});
    if (ranked.empty()) {
        std::cerr << "Expected ranked match\n";
        return EXIT_FAILURE;
    }
    const auto adapters = bridge.resolve_adapters(ranked.front());
    if (adapters.empty() || adapters.front().adapter_id != "js8call") {
        std::cerr << "Expected adapter resolution\n";
        return EXIT_FAILURE;
    }

    std::cout << "external decoder bridge ok\n";
    return EXIT_SUCCESS;
}
