#pragma once
#include "sdr/audio/core/audio_types.hpp"
#include "sdr/audio/playback/audio_playback_session.hpp"
#include <memory>

namespace sdr::dsp::demod {

class LiveAudioHandoff {
public:
    explicit LiveAudioHandoff(std::shared_ptr<sdr::audio::playback::IAudioPlaybackSession> playback)
        : playback_(std::move(playback)) {}

    bool push_am_pcm(const sdr::audio::core::PcmFrameBlock& block)   { return push(block); }
    bool push_nfm_pcm(const sdr::audio::core::PcmFrameBlock& block)  { return push(block); }
    bool push_wfm_pcm(const sdr::audio::core::PcmFrameBlock& block)  { return push(block); }
    bool push_voice_pcm(const sdr::audio::core::PcmFrameBlock& block){ return push(block); }

private:
    bool push(const sdr::audio::core::PcmFrameBlock& block) {
        return playback_ ? playback_->push(block) : false;
    }

    std::shared_ptr<sdr::audio::playback::IAudioPlaybackSession> playback_;
};

} // namespace sdr::dsp::demod
