#pragma once
#include <cstdint>

#ifdef _WIN32
  #ifdef SDR_AUDIO_BRIDGE_EXPORTS
    #define SDR_AUDIO_API __declspec(dllexport)
  #else
    #define SDR_AUDIO_API __declspec(dllimport)
  #endif
#else
  #define SDR_AUDIO_API
#endif

extern "C" {

static constexpr uint32_t SDR_AUDIO_BRIDGE_ABI_VERSION = 1;

struct SdrAudioDeviceInfoC {
    uint32_t struct_size;
    uint32_t abi_version;
    char id[128];
    char name[128];
    uint32_t is_default;
    uint32_t is_virtual;
    uint32_t direction;
};

struct SdrAudioPlaybackHandleC {
    uint64_t value;
};

struct SdrAudioPlaybackHealthC {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t started;
    uint32_t device_lost;
    uint64_t pushed_frames;
    uint64_t rendered_frames;
    uint64_t dropped_frames;
    uint64_t underruns;
    uint64_t overruns;
    float level_peak;
    float level_rms;
};

SDR_AUDIO_API int sdr_audio_list_output_devices(SdrAudioDeviceInfoC* out_rows, uint32_t* inout_count);
SDR_AUDIO_API int sdr_audio_list_input_devices(SdrAudioDeviceInfoC* out_rows, uint32_t* inout_count);

SDR_AUDIO_API int sdr_audio_playback_create(const char* device_id, uint32_t sample_rate, uint32_t channels, SdrAudioPlaybackHandleC* out_handle);
SDR_AUDIO_API int sdr_audio_playback_start(SdrAudioPlaybackHandleC handle);
SDR_AUDIO_API int sdr_audio_playback_stop(SdrAudioPlaybackHandleC handle);
SDR_AUDIO_API int sdr_audio_playback_destroy(SdrAudioPlaybackHandleC handle);
SDR_AUDIO_API int sdr_audio_playback_get_health(SdrAudioPlaybackHandleC handle, SdrAudioPlaybackHealthC* out_health);
SDR_AUDIO_API int sdr_audio_playback_push_float32(SdrAudioPlaybackHandleC handle, const float* samples, uint32_t sample_count, uint32_t sample_rate, uint32_t channels);
SDR_AUDIO_API const char* sdr_audio_last_error_message();

}
