#pragma once

#include <cstddef>
#include <string>

namespace sdr::platform::config {

struct AppConfig {
    std::string default_backend {"fake"};
    double default_center_frequency_hz {100'000'000.0};
    double default_sample_rate_sps {2'000'000.0};
    double default_bandwidth_hz {1'500'000.0};
    std::size_t stream_buffer_capacity {1 << 15};
    std::size_t stream_read_batch_size {4096};
};

class ConfigService {
public:
    ConfigService() = default;
    explicit ConfigService(AppConfig config);

    [[nodiscard]] const AppConfig& current() const noexcept;
    void update(AppConfig config);

private:
    AppConfig config_ {};
};

} // namespace sdr::platform::config
