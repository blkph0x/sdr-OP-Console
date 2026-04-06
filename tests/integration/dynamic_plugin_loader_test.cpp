#include "sdr/plugins/host/plugin_host.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
int main() {
    namespace fs = std::filesystem;
    sdr::platform::telemetry::TelemetryBus telemetry;
    sdr::plugins::host::PluginHost host(&telemetry);
#if defined(_WIN32)
    const fs::path plugin_path = fs::current_path() / "peak_marker_plugin.dll";
#elif defined(__APPLE__)
    const fs::path plugin_path = fs::current_path() / "peak_marker_plugin.dylib";
#else
    const fs::path plugin_path = fs::current_path() / "peak_marker_plugin.so";
#endif
    assert(fs::exists(plugin_path));
    const auto result = host.load_detector_plugin_library(plugin_path);
    assert(result.loaded);
    const auto descriptors = host.descriptors();
    assert(!descriptors.empty());
    assert(descriptors.front().id == "sample.peak_marker");
    std::cout << "dynamic plugin loader test passed\n";
    return 0;
}
