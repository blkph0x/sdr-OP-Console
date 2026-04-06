#include "sdr/audio/devices/audio_device_provider.hpp"
#include "sdr/audio/playback/audio_playback_session.hpp"
#include "sdr/dsp/demod/audio_handoff.hpp"
#include <cassert>

int main() {
    auto devices = sdr::audio::devices::enumerate_output_devices();
    assert(!devices.empty());

    auto session = sdr::audio::playback::create_wasapi_playback_session(devices.front().id, 48000, 1);
    assert(session);
    assert(session->start());

    sdr::dsp::demod::LiveAudioHandoff handoff(session);
    sdr::audio::core::PcmFrameBlock block;
    block.sample_rate = 48000;
    block.channels = 1;
    block.float_samples = {0.0f, 0.25f, -0.25f, 0.1f, -0.1f};

    assert(handoff.push_am_pcm(block));
    assert(handoff.push_nfm_pcm(block));
    assert(handoff.push_wfm_pcm(block));
    assert(handoff.push_voice_pcm(block));

    auto health = session->health();
    assert(health.pushed_frames >= 20 / 1);

    session->stop();
    return 0;
}
