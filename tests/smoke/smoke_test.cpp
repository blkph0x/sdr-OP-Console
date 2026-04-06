#include "sdr/platform/runtime/service_lifecycle.hpp"

#include <cassert>
#include <memory>
#include <string>

namespace runtime = sdr::platform::runtime;

class DummyService final : public runtime::IService {
public:
    std::string name() const override { return "dummy"; }
    void initialize() override { state_ = runtime::ServiceState::initialized; }
    void start() override { state_ = runtime::ServiceState::running; }
    void stop() noexcept override { state_ = runtime::ServiceState::stopped; }
    runtime::ServiceState state() const noexcept override { return state_; }

private:
    runtime::ServiceState state_ {runtime::ServiceState::created};
};

int main() {
    runtime::ServiceLifecycleManager lifecycle;
    auto service = std::make_shared<DummyService>();
    lifecycle.register_service(service);

    lifecycle.initialize_all();
    lifecycle.start_all();
    lifecycle.stop_all();

    assert(lifecycle.size() == 1);
    assert(service->state() == runtime::ServiceState::stopped);
    return 0;
}
