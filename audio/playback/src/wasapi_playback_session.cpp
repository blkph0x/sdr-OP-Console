#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "sdr/audio/playback/audio_playback_session.hpp"
#ifdef _WIN32
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "avrt.lib")
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace sdr::audio::playback {

namespace {

float rms_of(const std::vector<float>& samples) {
    if (samples.empty()) return 0.0f;
    double acc = 0.0;
    for (float s : samples) acc += static_cast<double>(s) * static_cast<double>(s);
    return static_cast<float>(std::sqrt(acc / static_cast<double>(samples.size())));
}

float peak_of(const std::vector<float>& samples) {
    float peak = 0.0f;
    for (float s : samples) peak = std::max(peak, std::abs(s));
    return peak;
}

#ifdef _WIN32
using Microsoft::WRL::ComPtr;

std::wstring utf8_to_wide(const std::string& value) {
    if (value.empty()) return {};
    const int len = ::MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (len <= 1) return {};
    std::wstring out(static_cast<size_t>(len - 1), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, out.data(), len);
    return out;
}
#endif

} // namespace

class WasapiPlaybackSession final : public IAudioPlaybackSession {
public:
    WasapiPlaybackSession(std::string device_id, uint32_t sample_rate, uint32_t channels)
        : device_id_(std::move(device_id)), sample_rate_(sample_rate), channels_(channels) {}

    ~WasapiPlaybackSession() override {
        stop();
    }

    bool start() override {
        if (running_.exchange(true)) return true;

#ifdef _WIN32
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        com_initialized_ = SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE;

        if (!initialize_wasapi()) {
            running_ = false;
            health_.device_lost = true;
            return false;
        }
#endif
        health_.started = true;
        worker_ = std::thread([this] { render_loop(); });
        return true;
    }

    void stop() override {
        if (!running_.exchange(false)) return;
        cv_.notify_all();
        if (worker_.joinable()) worker_.join();

#ifdef _WIN32
        if (audio_client_) audio_client_->Stop();
        render_client_.Reset();
        audio_client_.Reset();
        device_.Reset();
        enumerator_.Reset();
        if (render_event_) {
            ::CloseHandle(render_event_);
            render_event_ = nullptr;
        }
        if (com_initialized_) {
            CoUninitialize();
            com_initialized_ = false;
        }
#endif
        health_.started = false;
    }

    bool push(const core::PcmFrameBlock& block) override {
        if (!running_) {
            ++health_.dropped_frames;
            return false;
        }
        if (block.float_samples.empty()) {
            return true;
        }

        std::lock_guard<std::mutex> lock(mu_);
        if (queue_.size() > 128) {
            queue_.pop_front();
            ++health_.overruns;
        }
        queue_.push_back(block);
        health_.pushed_frames += static_cast<uint64_t>(block.float_samples.size() / std::max(1u, block.channels));
        health_.level_peak = std::max(health_.level_peak, peak_of(block.float_samples));
        health_.level_rms = std::max(health_.level_rms, rms_of(block.float_samples));
        cv_.notify_all();
        return true;
    }

    core::AudioHealthSnapshot health() const override {
        return health_;
    }

    std::string device_id() const override {
        return device_id_;
    }

private:
#ifdef _WIN32
    bool initialize_wasapi() {
        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                      __uuidof(IMMDeviceEnumerator),
                                      reinterpret_cast<void**>(enumerator_.GetAddressOf()));
        if (FAILED(hr)) return false;

        std::wstring wide_id = utf8_to_wide(device_id_);
        if (!wide_id.empty()) {
            hr = enumerator_->GetDevice(wide_id.c_str(), &device_);
        } else {
            hr = enumerator_->GetDefaultAudioEndpoint(eRender, eConsole, &device_);
        }
        if (FAILED(hr)) return false;

        hr = device_->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                               reinterpret_cast<void**>(audio_client_.GetAddressOf()));
        if (FAILED(hr)) return false;

        WAVEFORMATEX* mix = nullptr;
        hr = audio_client_->GetMixFormat(&mix);
        if (FAILED(hr) || !mix) return false;

        mix_format_.reset(mix);
        channels_ = std::max<uint32_t>(1u, static_cast<uint32_t>(mix_format_->nChannels));

        REFERENCE_TIME buffer_duration = 200000; // 20 ms
        hr = audio_client_->Initialize(
            AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
            buffer_duration,
            0,
            mix_format_.get(),
            nullptr);
        if (FAILED(hr)) return false;

        hr = audio_client_->GetBufferSize(&buffer_frames_);
        if (FAILED(hr)) return false;

        hr = audio_client_->GetService(__uuidof(IAudioRenderClient),
                                       reinterpret_cast<void**>(render_client_.GetAddressOf()));
        if (FAILED(hr)) return false;

        render_event_ = ::CreateEvent(nullptr, FALSE, FALSE, nullptr);
        if (!render_event_) return false;

        hr = audio_client_->SetEventHandle(render_event_);
        if (FAILED(hr)) return false;

        hr = audio_client_->Start();
        if (FAILED(hr)) return false;

        return true;
    }
#endif

    void render_loop() {
        while (running_) {
#ifdef _WIN32
            if (render_event_) {
                ::WaitForSingleObject(render_event_, 50);
            } else {
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait_for(lock, std::chrono::milliseconds(20));
            }

            UINT32 padding = 0;
            if (!audio_client_ || FAILED(audio_client_->GetCurrentPadding(&padding))) {
                ++health_.underruns;
                continue;
            }
            UINT32 available = buffer_frames_ > padding ? (buffer_frames_ - padding) : 0;
            if (available == 0) continue;

            BYTE* data = nullptr;
            if (FAILED(render_client_->GetBuffer(available, &data)) || !data) {
                ++health_.underruns;
                continue;
            }

            std::vector<float> chunk;
            {
                std::lock_guard<std::mutex> lock(mu_);
                while (!queue_.empty() && chunk.size() < available * channels_) {
                    auto front = std::move(queue_.front());
                    queue_.pop_front();
                    if (front.channels == channels_) {
                        chunk.insert(chunk.end(), front.float_samples.begin(), front.float_samples.end());
                    } else if (front.channels == 1 && channels_ == 2) {
                        for (float s : front.float_samples) {
                            chunk.push_back(s);
                            chunk.push_back(s);
                        }
                    } else {
                        chunk.insert(chunk.end(), front.float_samples.begin(), front.float_samples.end());
                    }
                }
            }

            const size_t want = static_cast<size_t>(available) * static_cast<size_t>(channels_);
            if (chunk.size() < want) {
                chunk.resize(want, 0.0f);
                ++health_.underruns;
            }

            if (mix_format_ && mix_format_->wBitsPerSample == 32 &&
                mix_format_->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
                std::memcpy(data, chunk.data(), want * sizeof(float));
            } else if (mix_format_ && mix_format_->wBitsPerSample == 16) {
                auto* pcm16 = reinterpret_cast<int16_t*>(data);
                for (size_t i = 0; i < want; ++i) {
                    float s = std::clamp(chunk[i], -1.0f, 1.0f);
                    pcm16[i] = static_cast<int16_t>(s * 32767.0f);
                }
            } else {
                std::memset(data, 0, want * sizeof(float));
            }

            render_client_->ReleaseBuffer(available, 0);
            health_.rendered_frames += available;
#else
            std::unique_lock<std::mutex> lock(mu_);
            cv_.wait_for(lock, std::chrono::milliseconds(20));
            if (queue_.empty()) {
                ++health_.underruns;
            } else {
                auto blk = std::move(queue_.front());
                queue_.pop_front();
                health_.rendered_frames += static_cast<uint64_t>(blk.float_samples.size() / std::max(1u, blk.channels));
            }
#endif
        }
    }

#ifdef _WIN32
    struct CoTaskMemDeleter {
        void operator()(WAVEFORMATEX* p) const { if (p) CoTaskMemFree(p); }
    };
#endif

    std::string device_id_;
    uint32_t sample_rate_{48000};
    uint32_t channels_{2};
    std::atomic<bool> running_{false};
    mutable std::mutex mu_;
    std::condition_variable cv_;
    std::deque<core::PcmFrameBlock> queue_;
    std::thread worker_;
    core::AudioHealthSnapshot health_{};

#ifdef _WIN32
    bool com_initialized_{false};
    ComPtr<IMMDeviceEnumerator> enumerator_;
    ComPtr<IMMDevice> device_;
    ComPtr<IAudioClient> audio_client_;
    ComPtr<IAudioRenderClient> render_client_;
    std::unique_ptr<WAVEFORMATEX, CoTaskMemDeleter> mix_format_;
    HANDLE render_event_{nullptr};
    UINT32 buffer_frames_{0};
#endif
};

std::shared_ptr<IAudioPlaybackSession> create_wasapi_playback_session(
    const std::string& device_id,
    uint32_t sample_rate,
    uint32_t channels) {
    return std::make_shared<WasapiPlaybackSession>(device_id, sample_rate, channels);
}

} // namespace sdr::audio::playback
