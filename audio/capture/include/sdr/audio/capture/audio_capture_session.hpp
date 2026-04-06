#pragma once
#include "sdr/audio/core/audio_types.hpp"
#include <functional>
#include <memory>
#include <string>

namespace sdr::audio::capture {

using CaptureCallback = std::function<void(const core::PcmFrameBlock&)>;

class IAudioCaptureSession {
public:
    virtual ~IAudioCaptureSession() = default;
    virtual bool start(CaptureCallback cb) = 0;
    virtual void stop() = 0;
    virtual core::AudioHealthSnapshot health() const = 0;
    virtual std::string device_id() const = 0;
};

std::shared_ptr<IAudioCaptureSession> create_wasapi_capture_session(
    const std::string& device_id,
    uint32_t sample_rate,
    uint32_t channels);

} // namespace sdr::audio::capture
