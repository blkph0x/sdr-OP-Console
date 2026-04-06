#pragma once

#include "sdr/plugins/sdk/plugin_api.hpp"
#include "sdr/plugins/shared/dynamic_plugin_loader.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sdr::plugins::host {

struct PluginLoadResult {
    std::string plugin_id;
    bool loaded {false};
    std::string message;
};

class PluginHost {
public:
    explicit PluginHost(sdr::platform::telemetry::TelemetryBus* telemetry_bus = nullptr)
        : telemetry_bus_(telemetry_bus) {}

    PluginLoadResult load_detector_plugin_library(const std::filesystem::path& path) {
        auto plugin = sdr::plugins::shared::load_detector_plugin(path);
        return register_detector_plugin(std::move(plugin));
    }

    PluginLoadResult register_detector_plugin(std::shared_ptr<sdr::plugins::sdk::IDetectorPlugin> plugin) {
        const auto& descriptor = plugin->descriptor();
        if (descriptor.api_version != sdr::plugins::sdk::plugin_api_version) {
            return {descriptor.id, false, "api version mismatch"};
        }
        if (plugins_.contains(descriptor.id)) {
            return {descriptor.id, false, "duplicate plugin id"};
        }
        plugins_.emplace(descriptor.id, std::move(plugin));
        if (telemetry_bus_ != nullptr) {
            telemetry_bus_->publish("plugin.loaded", descriptor.id, "detector plugin registered");
        }
        return {descriptor.id, true, "loaded"};
    }

    [[nodiscard]] std::vector<sdr::plugins::sdk::PluginDescriptor> descriptors() const {
        std::vector<sdr::plugins::sdk::PluginDescriptor> values;
        values.reserve(plugins_.size());
        for (const auto& [_, plugin] : plugins_) {
            values.push_back(plugin->descriptor());
        }
        return values;
    }

    [[nodiscard]] std::unique_ptr<sdr::detection::core::IDetector> create_detector(std::string_view plugin_id) const {
        const auto iterator = plugins_.find(std::string(plugin_id));
        if (iterator == plugins_.end()) {
            throw std::runtime_error("plugin not registered");
        }
        return iterator->second->create_detector_factory()();
    }

private:
    std::unordered_map<std::string, std::shared_ptr<sdr::plugins::sdk::IDetectorPlugin>> plugins_;
    sdr::platform::telemetry::TelemetryBus* telemetry_bus_ {nullptr};
};

} // namespace sdr::plugins::host
