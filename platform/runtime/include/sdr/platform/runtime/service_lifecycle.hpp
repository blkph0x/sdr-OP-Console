#pragma once

#include <memory>
#include <string>
#include <vector>

namespace sdr::platform::runtime {

enum class ServiceState {
    created,
    initialized,
    running,
    stopped,
    failed
};

class IService {
public:
    virtual ~IService() = default;
    virtual std::string name() const = 0;
    virtual void initialize() = 0;
    virtual void start() = 0;
    virtual void stop() noexcept = 0;
    virtual ServiceState state() const noexcept = 0;
};

class ServiceLifecycleManager {
public:
    void register_service(std::shared_ptr<IService> service);
    void initialize_all();
    void start_all();
    void stop_all() noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    std::vector<std::shared_ptr<IService>> services_;
};

} // namespace sdr::platform::runtime
