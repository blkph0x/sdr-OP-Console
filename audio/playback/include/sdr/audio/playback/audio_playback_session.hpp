#pragma once
#include "sdr/audio/core/audio_types.hpp"
#include <memory>
#include <string>

namespace sdr::audio::playback {

class IAudioPlaybackSession {
public:
    virtual ~IAudioPlaybackSession() = default;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual bool push(const core::PcmFrameBlock& block) = 0;
    virtual core::AudioHealthSnapshot health() const = 0;
    virtual std::string device_id() const = 0;
};

std::shared_ptr<IAudioPlaybackSession> create_wasapi_playback_session(
    const std::string& device_id,
    uint32_t sample_rate,
    uint32_t channels);

} // namespace sdr::audio::playback
