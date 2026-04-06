#include "sdr/audio/interop/audio_c_api.hpp"
#include "sdr/audio/devices/audio_device_provider.hpp"
#include "sdr/audio/playback/audio_playback_session.hpp"
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <memory>

namespace {
using SessionPtr = std::shared_ptr<sdr::audio::playback::IAudioPlaybackSession>;
std::mutex g_mu;
std::unordered_map<uint64_t, SessionPtr> g_sessions;
uint64_t g_next_id = 1;
thread_local std::string g_last_error;

void set_error(const char* msg) {
    g_last_error = msg ? msg : "unknown error";
}

int copy_devices(const std::vector<sdr::audio::core::DeviceCapability>& devices,
                 SdrAudioDeviceInfoC* out_rows,
                 uint32_t* inout_count) {
    if (!inout_count) {
        set_error("inout_count is null");
        return -1;
    }
    const uint32_t needed = static_cast<uint32_t>(devices.size());
    if (!out_rows) {
        *inout_count = needed;
        return 0;
    }
    const uint32_t count = std::min(*inout_count, needed);
    for (uint32_t i = 0; i < count; ++i) {
        out_rows[i].struct_size = sizeof(SdrAudioDeviceInfoC);
        out_rows[i].abi_version = SDR_AUDIO_BRIDGE_ABI_VERSION;
        std::strncpy(out_rows[i].id, devices[i].id.c_str(), sizeof(out_rows[i].id) - 1);
        std::strncpy(out_rows[i].name, devices[i].name.c_str(), sizeof(out_rows[i].name) - 1);
        out_rows[i].id[sizeof(out_rows[i].id) - 1] = 0;
        out_rows[i].name[sizeof(out_rows[i].name) - 1] = 0;
        out_rows[i].is_default = devices[i].is_default ? 1u : 0u;
        out_rows[i].is_virtual = devices[i].is_virtual ? 1u : 0u;
        out_rows[i].direction = devices[i].direction == sdr::audio::core::Direction::Output ? 0u : 1u;
    }
    *inout_count = needed;
    return 0;
}

SessionPtr find_session(SdrAudioPlaybackHandleC handle) {
    std::lock_guard<std::mutex> lock(g_mu);
    auto it = g_sessions.find(handle.value);
    if (it == g_sessions.end()) return {};
    return it->second;
}
}

extern "C" {

int sdr_audio_list_output_devices(SdrAudioDeviceInfoC* out_rows, uint32_t* inout_count) {
    return copy_devices(sdr::audio::devices::enumerate_output_devices(), out_rows, inout_count);
}

int sdr_audio_list_input_devices(SdrAudioDeviceInfoC* out_rows, uint32_t* inout_count) {
    return copy_devices(sdr::audio::devices::enumerate_input_devices(), out_rows, inout_count);
}

int sdr_audio_playback_create(const char* device_id, uint32_t sample_rate, uint32_t channels, SdrAudioPlaybackHandleC* out_handle) {
    if (!out_handle) {
        set_error("out_handle is null");
        return -1;
    }
    std::string id = device_id ? device_id : sdr::audio::devices::default_output_device().id;
    auto session = sdr::audio::playback::create_wasapi_playback_session(id, sample_rate, channels);
    if (!session) {
        set_error("failed to create playback session");
        return -2;
    }
    std::lock_guard<std::mutex> lock(g_mu);
    const uint64_t key = g_next_id++;
    g_sessions[key] = std::move(session);
    out_handle->value = key;
    return 0;
}

int sdr_audio_playback_start(SdrAudioPlaybackHandleC handle) {
    auto session = find_session(handle);
    if (!session) {
        set_error("invalid playback handle");
        return -1;
    }
    return session->start() ? 0 : -2;
}

int sdr_audio_playback_stop(SdrAudioPlaybackHandleC handle) {
    auto session = find_session(handle);
    if (!session) {
        set_error("invalid playback handle");
        return -1;
    }
    session->stop();
    return 0;
}

int sdr_audio_playback_destroy(SdrAudioPlaybackHandleC handle) {
    std::lock_guard<std::mutex> lock(g_mu);
    auto it = g_sessions.find(handle.value);
    if (it == g_sessions.end()) {
        set_error("invalid playback handle");
        return -1;
    }
    it->second->stop();
    g_sessions.erase(it);
    return 0;
}

int sdr_audio_playback_get_health(SdrAudioPlaybackHandleC handle, SdrAudioPlaybackHealthC* out_health) {
    if (!out_health) {
        set_error("out_health is null");
        return -1;
    }
    auto session = find_session(handle);
    if (!session) {
        set_error("invalid playback handle");
        return -2;
    }
    auto h = session->health();
    out_health->struct_size = sizeof(SdrAudioPlaybackHealthC);
    out_health->abi_version = SDR_AUDIO_BRIDGE_ABI_VERSION;
    out_health->started = h.started ? 1u : 0u;
    out_health->device_lost = h.device_lost ? 1u : 0u;
    out_health->pushed_frames = h.pushed_frames;
    out_health->rendered_frames = h.rendered_frames;
    out_health->dropped_frames = h.dropped_frames;
    out_health->underruns = h.underruns;
    out_health->overruns = h.overruns;
    out_health->level_peak = h.level_peak;
    out_health->level_rms = h.level_rms;
    return 0;
}


int sdr_audio_playback_push_float32(SdrAudioPlaybackHandleC handle, const float* samples, uint32_t sample_count, uint32_t sample_rate, uint32_t channels) {
    if (!samples || sample_count == 0 || channels == 0) {
        set_error("invalid audio samples");
        return -1;
    }
    auto session = find_session(handle);
    if (!session) {
        set_error("invalid playback handle");
        return -2;
    }
    sdr::audio::core::PcmFrameBlock block;
    block.format = sdr::audio::core::SampleFormat::Float32;
    block.sample_rate = sample_rate;
    block.channels = channels;
    block.float_samples.assign(samples, samples + sample_count);
    return session->push(block) ? 0 : -3;
}

const char* sdr_audio_last_error_message() {
    return g_last_error.c_str();
}

}
