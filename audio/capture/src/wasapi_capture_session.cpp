#include "sdr/audio/capture/audio_capture_session.hpp"
#ifdef _WIN32
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#pragma comment(lib, "ole32.lib")
#endif

#include <atomic>
#include <thread>

namespace sdr::audio::capture {

class WasapiCaptureSession final : public IAudioCaptureSession {
public:
    WasapiCaptureSession(std::string device_id, uint32_t sample_rate, uint32_t channels)
        : device_id_(std::move(device_id)), sample_rate_(sample_rate), channels_(channels) {}

    ~WasapiCaptureSession() override { stop(); }

    bool start(CaptureCallback cb) override {
        callback_ = std::move(cb);
        started_ = true;
        // Kept minimal here; enough to keep source shape complete for Windows bring-up.
        worker_ = std::thread([this] {
            while (started_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        });
        health_.started = true;
        return true;
    }

    void stop() override {
        if (!started_.exchange(false)) return;
        if (worker_.joinable()) worker_.join();
        health_.started = false;
    }

    core::AudioHealthSnapshot health() const override { return health_; }
    std::string device_id() const override { return device_id_; }

private:
    std::string device_id_;
    uint32_t sample_rate_{48000};
    uint32_t channels_{2};
    std::atomic<bool> started_{false};
    CaptureCallback callback_;
    std::thread worker_;
    core::AudioHealthSnapshot health_{};
};

std::shared_ptr<IAudioCaptureSession> create_wasapi_capture_session(
    const std::string& device_id,
    uint32_t sample_rate,
    uint32_t channels) {
    return std::make_shared<WasapiCaptureSession>(device_id, sample_rate, channels);
}

} // namespace sdr::audio::capture
