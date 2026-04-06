#include "sdr/devices/core/device_registry.hpp"

namespace sdr::devices::core {

void DeviceRegistry::register_factory(std::string backend_name, DeviceFactory factory) {
    if (backend_name.empty()) {
        throw std::invalid_argument("backend name must not be empty");
    }
    if (!factory) {
        throw std::invalid_argument("device factory must not be empty");
    }
    factories_[std::move(backend_name)] = std::move(factory);
}

bool DeviceRegistry::contains(std::string_view backend_name) const {
    return factories_.contains(std::string(backend_name));
}

std::vector<std::string> DeviceRegistry::backends() const {
    std::vector<std::string> names;
    names.reserve(factories_.size());
    for (const auto& [name, _] : factories_) {
        names.push_back(name);
    }
    return names;
}

std::unique_ptr<IRadioDevice> DeviceRegistry::create(std::string_view backend_name, const DeviceInfo& info) const {
    const auto it = factories_.find(std::string(backend_name));
    if (it == factories_.end()) {
        throw std::runtime_error("backend not registered");
    }
    return it->second(info);
}

void DeviceDiscoveryService::add_device(DeviceInfo info) {
    devices_.push_back(std::move(info));
}

std::vector<DeviceInfo> DeviceDiscoveryService::enumerate() const {
    return devices_;
}

std::vector<DeviceInfo> DeviceDiscoveryService::enumerate_backend(std::string_view backend_name) const {
    std::vector<DeviceInfo> filtered;
    for (const auto& device : devices_) {
        if (device.backend == backend_name) {
            filtered.push_back(device);
        }
    }
    return filtered;
}

} // namespace sdr::devices::core
