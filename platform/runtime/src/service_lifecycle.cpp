#include "sdr/platform/runtime/service_lifecycle.hpp"

#include <exception>
#include <stdexcept>

namespace sdr::platform::runtime {

void ServiceLifecycleManager::register_service(std::shared_ptr<IService> service) {
    if (!service) {
        throw std::invalid_argument("service must not be null");
    }
    services_.push_back(std::move(service));
}

void ServiceLifecycleManager::initialize_all() {
    for (const auto& service : services_) {
        service->initialize();
    }
}

void ServiceLifecycleManager::start_all() {
    try {
        for (const auto& service : services_) {
            service->start();
        }
    } catch (...) {
        stop_all();
        throw;
    }
}

void ServiceLifecycleManager::stop_all() noexcept {
    for (auto it = services_.rbegin(); it != services_.rend(); ++it) {
        try {
            (*it)->stop();
        } catch (...) {
            // Best-effort shutdown for bootstrap stage.
        }
    }
}

std::size_t ServiceLifecycleManager::size() const noexcept {
    return services_.size();
}

} // namespace sdr::platform::runtime
