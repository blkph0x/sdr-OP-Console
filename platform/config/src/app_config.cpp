#include "sdr/platform/config/app_config.hpp"

namespace sdr::platform::config {

ConfigService::ConfigService(AppConfig config) : config_(std::move(config)) {}

const AppConfig& ConfigService::current() const noexcept {
    return config_;
}

void ConfigService::update(AppConfig config) {
    config_ = std::move(config);
}

} // namespace sdr::platform::config
