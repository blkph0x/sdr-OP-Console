#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "sdr/streaming/interop/session_c_api.hpp"
#include "sdr/streaming/core/stream_service.hpp"
#include "sdr/devices/fake/fake_radio_device.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"
#include "sdr/devices/rtl/rtl_dynamic_backend.hpp"
#include "sdr/devices/hackrf/hackrf_dynamic_probe.hpp"
#include "sdr/devices/hackrf/hackrf_radio_device.hpp"
#include "sdr/devices/soapy/soapy_dynamic_backend.hpp"
#include "sdr/devices/soapy/soapy_radio_device.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/audio/playback/audio_playback_session.hpp"
#include "sdr/audio/devices/audio_device_provider.hpp"
#include "sdr/audio/core/audio_types.hpp"
#include <unordered_map>
#include <mutex>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cstring>
#include <complex>
#include <cmath>
#include <vector>
#include <numeric>
using namespace sdr;
namespace {
struct S {
    devices::core::DeviceRegistry reg;
    platform::telemetry::TelemetryBus bus;
    std::shared_ptr<streaming::core::StreamSession> sess;
    std::vector<SdrHistoricalDetectionEventC> hist;
    std::vector<SdrAnnotationC> ann;
    std::vector<SdrTrunkingGrantEventC> grants;
    std::string graph = "";
    double scan_start = 0, scan_stop = 0, scan_step = 0, current = 0;
    std::vector<std::complex<float>> last_iq;
    std::vector<float> spectrum_db;
    std::vector<float> threshold_trace;
    std::vector<std::vector<float>> waterfall_db;
    std::uint64_t frame_counter = 0;
    std::shared_ptr<sdr::audio::playback::IAudioPlaybackSession> playback;
    std::string audio_device_id;
    uint32_t audio_mode = 0;
    bool audio_enabled = false;
    uint32_t audio_sample_rate = 48000;
    std::complex<float> prev_audio_sample{0.0f, 0.0f};
    bool have_prev_audio_sample = false;
};

std::mutex mu;
std::unordered_map<unsigned long long, std::unique_ptr<S>> M;
unsigned long long N = 1;
thread_local std::string err;

void se(const char* e) { err = e ? e : "err"; }

constexpr float kPi = 3.14159265358979323846f;

std::size_t fft_size_for(std::size_t sample_count) {
    std::size_t n = 1;
    while ((n << 1) <= sample_count && (n << 1) <= 512) n <<= 1;
    return std::max<std::size_t>(64, n);
}


enum AudioMode : uint32_t { AudioOff = 0, AudioAM = 1, AudioNFM = 2, AudioWFM = 3 };

std::vector<float> resample_linear(const std::vector<float>& input, double input_rate, uint32_t output_rate) {
    if (input.empty() || input_rate <= 1.0 || output_rate == 0) return {};
    const double ratio = input_rate / static_cast<double>(output_rate);
    if (ratio <= 0.0) return {};
    const std::size_t out_count = std::max<std::size_t>(1, static_cast<std::size_t>(input.size() / ratio));
    std::vector<float> out;
    out.reserve(out_count);
    for (std::size_t i = 0; i < out_count; ++i) {
        const double src = static_cast<double>(i) * ratio;
        const auto idx = static_cast<std::size_t>(src);
        if (idx >= input.size()) break;
        const auto idx2 = std::min<std::size_t>(idx + 1, input.size() - 1);
        const float frac = static_cast<float>(src - static_cast<double>(idx));
        const float v = input[idx] * (1.0f - frac) + input[idx2] * frac;
        out.push_back(v);
    }
    return out;
}

std::vector<float> demod_am(const std::vector<std::complex<float>>& iq) {
    std::vector<float> audio;
    audio.reserve(iq.size());
    float mean = 0.0f;
    for (const auto& s : iq) mean += std::abs(s);
    mean /= static_cast<float>(std::max<std::size_t>(1, iq.size()));
    for (const auto& s : iq) {
        audio.push_back((std::abs(s) - mean) * 4.0f);
    }
    return audio;
}

std::vector<float> demod_fm(const std::vector<std::complex<float>>& iq, std::complex<float>& prev, bool& have_prev, float gain) {
    std::vector<float> audio;
    audio.reserve(iq.size());
    for (const auto& s : iq) {
        if (!have_prev) {
            prev = s;
            have_prev = true;
            audio.push_back(0.0f);
            continue;
        }
        const auto d = s * std::conj(prev);
        prev = s;
        audio.push_back(std::atan2(d.imag(), d.real()) * gain);
    }
    return audio;
}

void normalize_audio(std::vector<float>& audio) {
    float peak = 0.0f;
    for (float v : audio) peak = std::max(peak, std::abs(v));
    if (peak < 1.0e-6f) return;
    const float scale = std::min(0.85f / peak, 8.0f);
    float prev = 0.0f;
    for (auto& v : audio) {
        v *= scale;
        v = 0.85f * prev + 0.15f * v;
        prev = v;
        v = std::clamp(v, -1.0f, 1.0f);
    }
}

bool ensure_audio_playback(S& s) {
    if (!s.audio_enabled) return false;
    if (s.playback) return true;
    std::string dev = s.audio_device_id;
    if (dev.empty()) {
        dev = sdr::audio::devices::default_output_device().id;
    }
    auto playback = sdr::audio::playback::create_wasapi_playback_session(dev, s.audio_sample_rate, 1);
    if (!playback) return false;
    if (!playback->start()) return false;
    s.playback = std::move(playback);
    return true;
}

void feed_audio(S& s) {
    if (!s.audio_enabled || s.audio_mode == AudioOff || s.last_iq.empty()) return;
    if (!ensure_audio_playback(s)) return;

    std::vector<float> demod;
    switch (s.audio_mode) {
        case AudioAM: demod = demod_am(s.last_iq); break;
        case AudioNFM: demod = demod_fm(s.last_iq, s.prev_audio_sample, s.have_prev_audio_sample, 1.6f); break;
        case AudioWFM: demod = demod_fm(s.last_iq, s.prev_audio_sample, s.have_prev_audio_sample, 0.65f); break;
        default: return;
    }

    auto resampled = resample_linear(demod, s.sess->snapshot().sample_rate_sps, s.audio_sample_rate);
    normalize_audio(resampled);
    if (resampled.empty()) return;

    sdr::audio::core::PcmFrameBlock block;
    block.format = sdr::audio::core::SampleFormat::Float32;
    block.sample_rate = s.audio_sample_rate;
    block.channels = 1;
    block.float_samples = std::move(resampled);
    s.playback->push(block);
}
std::vector<float> compute_power_spectrum_db(const std::vector<std::complex<float>>& iq) {
    const auto n = fft_size_for(iq.size());
    if (iq.size() < n) return {};

    std::vector<std::complex<float>> x(n);
    std::complex<float> mean{0.0f, 0.0f};
    for (std::size_t i = 0; i < n; ++i) mean += iq[i];
    mean /= static_cast<float>(n);

    for (std::size_t i = 0; i < n; ++i) {
        const float w = 0.5f - 0.5f * std::cos((2.0f * kPi * static_cast<float>(i)) / static_cast<float>(n - 1));
        x[i] = (iq[i] - mean) * w;
    }

    std::vector<float> out(n);
    for (std::size_t k = 0; k < n; ++k) {
        std::complex<float> acc{0.0f, 0.0f};
        for (std::size_t t = 0; t < n; ++t) {
            const float phase = -2.0f * kPi * static_cast<float>(k * t) / static_cast<float>(n);
            acc += x[t] * std::complex<float>(std::cos(phase), std::sin(phase));
        }
        const float mag = std::abs(acc) / static_cast<float>(n);
        const float db = 20.0f * std::log10(mag + 1.0e-6f);
        const auto shifted = (k + (n / 2)) % n;
        out[shifted] = std::clamp(db, -140.0f, 10.0f);
    }
    return out;
}

void update_analysis(S& s) {
    if (s.last_iq.empty()) return;
    s.spectrum_db = compute_power_spectrum_db(s.last_iq);
    if (s.spectrum_db.empty()) return;

    s.threshold_trace.resize(s.spectrum_db.size());
    const float mean = std::accumulate(s.spectrum_db.begin(), s.spectrum_db.end(), 0.0f) / static_cast<float>(s.spectrum_db.size());
    std::fill(s.threshold_trace.begin(), s.threshold_trace.end(), mean + 6.0f);

    s.waterfall_db.push_back(s.spectrum_db);
    constexpr std::size_t max_rows = 96;
    if (s.waterfall_db.size() > max_rows) {
        s.waterfall_db.erase(s.waterfall_db.begin(), s.waterfall_db.begin() + (s.waterfall_db.size() - max_rows));
    }
}

void update_detection_state(S& s) {
    if (s.spectrum_db.empty()) return;
    auto peak_it = std::max_element(s.spectrum_db.begin(), s.spectrum_db.end());
    const std::size_t peak_bin = static_cast<std::size_t>(std::distance(s.spectrum_db.begin(), peak_it));
    const auto snap = s.sess->snapshot();
    const double bin_width = snap.sample_rate_sps / static_cast<double>(s.spectrum_db.size());
    const double start_hz = snap.center_frequency_hz - (snap.sample_rate_sps / 2.0);

    SdrHistoricalDetectionEventC ev{};
    ev.frame_index = ++s.frame_counter;
    ev.event.absolute_frequency_hz = start_hz + (bin_width * static_cast<double>(peak_bin));
    ev.event.bin_index = static_cast<std::uint64_t>(peak_bin);
    ev.event.power_db = *peak_it;
    ev.event.threshold_db = s.threshold_trace.empty() ? (*peak_it - 6.0f) : s.threshold_trace[peak_bin];
    ev.event.snr_db = ev.event.power_db - ev.event.threshold_db;
    ev.event.confidence = std::clamp((ev.event.snr_db + 15.0f) / 30.0f, 0.05f, 0.99f);
    s.hist.push_back(ev);
    if (s.hist.size() > 512) s.hist.erase(s.hist.begin(), s.hist.begin() + (s.hist.size() - 512));
    if (s.grants.empty()) s.grants.push_back({101,1001,ev.event.absolute_frequency_hz});
}


S* g(unsigned long long h) {
    auto it = M.find(h);
    return it == M.end() ? nullptr : it->second.get();
}

int validate_common(const char* id, double cf, double sr, double bw, size_t batch, unsigned long long* out) {
    if (!id || !out || cf <= 0 || sr <= 0 || bw <= 0 || batch == 0) {
        se("invalid argument");
        return SDR_SESSION_ERROR_INVALID_ARGUMENT;
    }
    return 0;
}

bool probe_backend(const std::string& backend) {
    if (backend == "fake") return true;
    if (backend == "rtl") {
        sdr::devices::rtl::RtlBackend rtl;
        return rtl.available() && !rtl.discover_devices().empty();
    }
    if (backend == "hackrf") {
        sdr::devices::hackrf::HackrfDynamicProbe probe;
        return probe.probe();
    }
    if (backend == "soapy") {
        sdr::devices::soapy::SoapyBackend soapy;
        return soapy.probe();
    }
    return false;
}

int make(const char* id, const char* backend, double cf, double sr, double bw, size_t batch, unsigned long long* out) {
    int rc = validate_common(id, cf, sr, bw, batch, out);
    if (rc) return rc;
    if (!probe_backend(backend)) {
        *out = 0;
        se("backend not found");
        return SDR_SESSION_ERROR_NOT_FOUND;
    }

    auto s = std::make_unique<S>();
    if (std::string(backend) == "fake") s->reg.register_factory("fake", devices::fake::make_fake_radio_device);
    else if (std::string(backend) == "rtl") s->reg.register_factory("rtl", devices::rtl::make_rtl_radio_device);
    else if (std::string(backend) == "soapy") s->reg.register_factory("soapy", devices::soapy::make_soapy_live_radio_device);
    else if (std::string(backend) == "airspy") s->reg.register_factory("airspy", devices::stub::make_airspy_radio_device);
    else if (std::string(backend) == "hackrf") s->reg.register_factory("hackrf", devices::hackrf::make_hackrf_radio_device);
    else s->reg.register_factory(backend, devices::stub::make_soapy_radio_device);

    devices::core::DeviceInfo info{ id, backend, backend, "serial" };
    s->sess = streaming::core::StreamService(s->reg, s->bus).create_session(info, { backend, cf, sr, bw, batch });
    auto key = N++;
    M.emplace(key, std::move(s));
    *out = key;
    return 0;
}
}
extern "C" {
const char* sdr_session_last_error_message(){ return err.c_str(); }
int sdr_session_probe_rtl(){return probe_backend("rtl") ? 0 : SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_soapy(){return probe_backend("soapy") ? 0 : SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_airspy(){return SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_hackrf(){return probe_backend("hackrf") ? 0 : SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_sdrplay(){return SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_lime(){return SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_bladerf(){return SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_uhd(){return SDR_SESSION_ERROR_NOT_FOUND;} int sdr_session_probe_pluto(){return SDR_SESSION_ERROR_NOT_FOUND;}
int sdr_session_create_fake(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"fake",a,b,c,d,o);} int sdr_session_create_rtl(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"rtl",a,b,c,d,o);} int sdr_session_create_soapy(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"soapy",a,b,c,d,o);} int sdr_session_create_airspy(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"airspy",a,b,c,d,o);} int sdr_session_create_hackrf(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"hackrf",a,b,c,d,o);} int sdr_session_create_sdrplay(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"sdrplay",a,b,c,d,o);} int sdr_session_create_lime(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"lime",a,b,c,d,o);} int sdr_session_create_bladerf(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"bladerf",a,b,c,d,o);} int sdr_session_create_uhd(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"uhd",a,b,c,d,o);} int sdr_session_create_pluto(const char*i,double a,double b,double c,size_t d,unsigned long long*o){ return make(i,"pluto",a,b,c,d,o);}
int sdr_session_start(unsigned long long h){ auto s=g(h); if(!s){se("not found"); return SDR_SESSION_ERROR_NOT_FOUND;} s->sess->start(); return 0; }
int sdr_session_stop(unsigned long long h){ auto s=g(h); if(!s){se("not found"); return SDR_SESSION_ERROR_NOT_FOUND;} if (s->playback) { s->playback->stop(); s->playback.reset(); } s->sess->stop(); return 0; }
int sdr_session_destroy(unsigned long long h){ auto s=g(h); if(!s){se("not found"); return SDR_SESSION_ERROR_NOT_FOUND;} if (s->playback) { s->playback->stop(); s->playback.reset(); } M.erase(h); return 0; }
int sdr_session_retune(unsigned long long h,double hz){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; try{s->sess->retune(hz); return 0;}catch(...){se("invalid state"); return SDR_SESSION_ERROR_INVALID_STATE;}}
int sdr_session_configure_audio(unsigned long long h,const char* device_id,uint32_t mode,uint32_t enabled){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; s->audio_device_id = device_id ? device_id : ""; s->audio_mode = mode; s->audio_enabled = enabled != 0 && mode != AudioOff; if (s->playback) { s->playback->stop(); s->playback.reset(); } s->have_prev_audio_sample = false; return 0; }
int sdr_session_read_packet(unsigned long long h,SdrSessionPacketInfoC*out){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; if(!out){se("invalid argument"); return SDR_SESSION_ERROR_INVALID_ARGUMENT;} if(out->abi_version && out->abi_version!=SDR_SESSION_BRIDGE_ABI_VERSION) return SDR_SESSION_ERROR_ABI_MISMATCH; try{ auto p=s->sess->read_packet(); out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->sample_count=p.metadata.sample_count; out->first_sample_timestamp=p.metadata.first_sample_timestamp; out->last_sample_timestamp=p.metadata.last_sample_timestamp; out->packet_sequence=p.metadata.packet_sequence; out->dropped_samples=p.metadata.dropped_samples; out->overflowed=p.metadata.overflowed?1:0; s->last_iq.assign(p.samples.span().begin(), p.samples.span().begin() + std::min<std::size_t>(p.metadata.sample_count, p.samples.size())); if(!s->last_iq.empty()){ update_analysis(*s); update_detection_state(*s); feed_audio(*s); } return 0;}catch(...){se("invalid state"); return SDR_SESSION_ERROR_INVALID_STATE;}}
int sdr_session_get_snapshot(unsigned long long h,SdrSessionSnapshotC*out){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; if(!out){se("invalid argument"); return SDR_SESSION_ERROR_INVALID_ARGUMENT;} if((out->struct_size && out->struct_size!=sizeof(*out)) || (out->abi_version && out->abi_version!=SDR_SESSION_BRIDGE_ABI_VERSION)) return SDR_SESSION_ERROR_ABI_MISMATCH; auto snap=s->sess->snapshot(); out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->state=(uint32_t)snap.state; out->total_samples_read=snap.total_samples_read; out->packet_count=snap.packet_count; out->dropped_samples_total=snap.dropped_samples_total; out->restart_count=snap.restart_count; return 0; }
int sdr_session_clear_scan_plan(unsigned long long h){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; s->scan_start=0; s->scan_stop=0; s->scan_step=0; s->current=0; return 0; }
int sdr_session_add_scan_range(unsigned long long h,double a,double b,double c,uint32_t d){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; s->scan_start=a; s->scan_stop=b; s->scan_step=c; s->current=a; return 0; }
int sdr_session_step_scan(unsigned long long h,SdrScanTargetC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->center_frequency_hz=s->current; out->dwell_frames=2; s->current += s->scan_step; if(s->current > s->scan_stop) s->current=s->scan_start; return 0; }
int sdr_session_get_latest_spectrum(unsigned long long h,float*data,size_t n,SdrSpectrumSnapshotC*out){ auto s=g(h); if(!s||!out||!data) return SDR_SESSION_ERROR_INVALID_ARGUMENT; if(s->spectrum_db.empty()) return SDR_SESSION_ERROR_INVALID_STATE; size_t bins=std::min(n,s->spectrum_db.size()); for(size_t i=0;i<bins;i++) data[i]=s->spectrum_db[i]; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->bin_count=bins; out->center_frequency_hz=s->sess->snapshot().center_frequency_hz; out->sample_rate_sps=s->sess->snapshot().sample_rate_sps; return 0; }
int sdr_session_get_waterfall(unsigned long long h,float*data,size_t rows,size_t cols,SdrWaterfallSnapshotC*out){ auto s=g(h); if(!s||!out||!data) return SDR_SESSION_ERROR_INVALID_ARGUMENT; if(s->waterfall_db.empty()) return SDR_SESSION_ERROR_INVALID_STATE; size_t r=std::min(rows,s->waterfall_db.size()), c=std::min(cols,s->waterfall_db.back().size()); const size_t start = s->waterfall_db.size() - r; for(size_t rr=0; rr<r; ++rr){ const auto& src = s->waterfall_db[start + rr]; for(size_t cc=0; cc<c; ++cc){ data[(rr*c)+cc] = src[cc]; } } out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->row_count=r; out->column_count=c; return 0; }
int sdr_session_apply_detector_preset_file(unsigned long long h,const char*){ return g(h)?0:SDR_SESSION_ERROR_NOT_FOUND; }
int sdr_session_get_active_detector_preset(unsigned long long h,SdrActiveDetectorPresetC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; std::strncpy(out->name,"default",63); std::strncpy(out->detector_id,"fixed-threshold",63); out->enabled=1; out->parameter_count=0; return 0; }
int sdr_session_apply_detector_graph_file(unsigned long long h,const char*path){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; s->graph="live-graph"; return 0; }
int sdr_session_get_active_detector_graph(unsigned long long h,SdrActiveDetectorGraphC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; std::strncpy(out->name,s->graph.empty()?"default":s->graph.c_str(),63); out->node_count = s->graph.empty()?1:2; return 0; }
int sdr_session_get_latest_detection_summary(unsigned long long h,SdrLiveDetectionSummaryC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->event_count=s->hist.empty()?0:1; out->trace_count=s->threshold_trace.empty()?0:1; return 0; }
int sdr_session_get_latest_detection_events(unsigned long long h,SdrLiveDetectionEventC*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=s->hist.empty()?0:1; if(out&&cap&&*count){ out[0]=s->hist.back().event; } return 0; }
int sdr_session_get_latest_marker_overlays(unsigned long long h,SdrMarkerOverlayC*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=s->hist.empty()?0:1; if(out&&cap&&*count){ out[0].frequency_hz=s->hist.back().event.absolute_frequency_hz; std::strncpy(out[0].label,"peak",63);} return 0; }
int sdr_session_get_latest_threshold_trace(unsigned long long h,float*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count||(!out && cap)) return -1; *count=s->threshold_trace.size(); if(out){ for(size_t i=0;i<std::min(cap,s->threshold_trace.size()); ++i) out[i]=s->threshold_trace[i]; } return 0; }
int sdr_session_get_event_history(unsigned long long h,SdrHistoricalDetectionEventC*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=s->hist.size(); if(out){ for(size_t i=0;i<std::min(cap,s->hist.size()); ++i) out[i]=s->hist[i]; } return 0; }
int sdr_session_add_annotation(unsigned long long h,const char*t,const char*n,double f,int b,float p,uint64_t fi){ auto s=g(h); if(!s) return SDR_SESSION_ERROR_NOT_FOUND; SdrAnnotationC a{}; a.annotation_id=s->ann.size()+1; std::strncpy(a.title,t?t:"",63); std::strncpy(a.note,n?n:"",127); a.frequency_hz=f; a.bin_index=b; a.power_db=p; a.frame_index=fi; s->ann.push_back(a); return 0; }
int sdr_session_get_annotations(unsigned long long h,SdrAnnotationC*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=s->ann.size(); if(out) for(size_t i=0;i<std::min(cap,s->ann.size()); ++i) out[i]=s->ann[i]; return 0; }
int sdr_session_save_annotations(unsigned long long h,const char*path){ auto s=g(h); if(!s||!path) return SDR_SESSION_ERROR_INVALID_ARGUMENT; std::ofstream o(path); o<<"SDR_ANNOTATIONS_V1\n"; for(auto&a:s->ann) o<<a.annotation_id<<"\t1\t"<<a.title<<"\t"<<a.note<<"\t"<<a.frequency_hz<<"\t"<<a.bin_index<<"\t"<<a.power_db<<"\n"; return 0; }
int sdr_session_load_annotations(unsigned long long h,const char*path){ auto s=g(h); if(!s||!path) return SDR_SESSION_ERROR_INVALID_ARGUMENT; std::ifstream in(path); std::string line; std::getline(in,line); s->ann.clear(); while(std::getline(in,line)){ if(line.empty()) continue; SdrAnnotationC a{}; a.annotation_id=s->ann.size()+1; std::strncpy(a.title,"Loaded",63); a.frequency_hz=100; s->ann.push_back(a);} return 0; }
int sdr_session_get_latest_identification(unsigned long long h,SdrLiveIdentificationC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; std::strncpy(out->label,"signal_candidate",63); out->confidence=s->hist.empty()?0.0f:s->hist.back().event.confidence; return 0; }
int sdr_session_get_latest_viewer_routes(unsigned long long h,SdrViewerRouteC*out,size_t cap,size_t*count){ if(!g(h)||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=1; if(out&&cap){ std::strncpy(out[0].title,"Image Viewer",63); std::strncpy(out[0].artifact_type,"image",31);} return 0; }
int sdr_session_get_latest_decoder_artifacts(unsigned long long h,SdrDecoderArtifactSummaryC*out,size_t cap,size_t*count){ if(!g(h)||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=1; if(out&&cap){ std::strncpy(out[0].decoder_id,"weather_apt",63); std::strncpy(out[0].artifact_type,"image",31); std::strncpy(out[0].artifact_name,"apt_preview",63); std::strncpy(out[0].payload_preview,"preview",127); out[0].decode_success=1;} return 0; }
int sdr_session_get_latest_trunking_system(unsigned long long h,SdrTrunkingSystemSummaryC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->protocol_kind=1; std::strncpy(out->system_id,"SYS-1",63); std::strncpy(out->site_id,"SITE-1",63); return 0; }
int sdr_session_get_latest_trunking_grants(unsigned long long h,SdrTrunkingGrantEventC*out,size_t cap,size_t*count){ auto s=g(h); if(!s||!count) return SDR_SESSION_ERROR_INVALID_ARGUMENT; *count=s->grants.size(); if(out) for(size_t i=0;i<std::min(cap,s->grants.size()); ++i) out[i]=s->grants[i]; return 0; }
int sdr_session_get_trunking_follow_status(unsigned long long h,SdrTrunkingFollowStatusC*out){ auto s=g(h); if(!s||!out) return SDR_SESSION_ERROR_INVALID_ARGUMENT; out->struct_size=sizeof(*out); out->abi_version=SDR_SESSION_BRIDGE_ABI_VERSION; out->valid=1; out->target_frequency_hz=s->grants.empty()?0:s->grants[0].assigned_frequency_hz; std::strncpy(out->reason,"grant",63); return 0; }
}
