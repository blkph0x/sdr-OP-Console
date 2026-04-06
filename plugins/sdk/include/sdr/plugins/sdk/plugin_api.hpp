#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::plugins::sdk {

inline constexpr std::uint32_t plugin_api_version = 1;

enum class PluginCapability : std::uint32_t {
    detector = 1,
    report_export = 2,
    analytics = 3,
};

struct PluginDescriptor {
    std::string id;
    std::string display_name;
    std::string vendor;
    std::string version;
    std::uint32_t api_version {plugin_api_version};
    std::vector<PluginCapability> capabilities;
};

using DetectorFactory = std::function<std::unique_ptr<sdr::detection::core::IDetector>()>;

class IDetectorPlugin {
public:
    virtual ~IDetectorPlugin() = default;
    [[nodiscard]] virtual const PluginDescriptor& descriptor() const noexcept = 0;
    [[nodiscard]] virtual DetectorFactory create_detector_factory() const = 0;
};

using CreateDetectorPluginFn = IDetectorPlugin* (*)();

} // namespace sdr::plugins::sdk
