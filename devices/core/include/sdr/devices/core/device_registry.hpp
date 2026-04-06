#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace sdr::devices::core {

using DeviceFactory = std::function<std::unique_ptr<IRadioDevice>(const DeviceInfo& info)>;

class DeviceRegistry {
public:
    void register_factory(std::string backend_name, DeviceFactory factory);
    [[nodiscard]] bool contains(std::string_view backend_name) const;
    [[nodiscard]] std::vector<std::string> backends() const;
    [[nodiscard]] std::unique_ptr<IRadioDevice> create(std::string_view backend_name, const DeviceInfo& info) const;

private:
    std::unordered_map<std::string, DeviceFactory> factories_;
};

class DeviceDiscoveryService {
public:
    void add_device(DeviceInfo info);
    [[nodiscard]] std::vector<DeviceInfo> enumerate() const;
    [[nodiscard]] std::vector<DeviceInfo> enumerate_backend(std::string_view backend_name) const;

private:
    std::vector<DeviceInfo> devices_;
};

} // namespace sdr::devices::core
