#include "sdr/detection/ca_cfar/ca_cfar_detector.hpp"
#include "sdr/detection/core/detector_runtime.hpp"
#include "sdr/detection/fixed_threshold/fixed_threshold_detector.hpp"
#include "sdr/dsp/spectrum/overlap_psd_processor.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"

#include <cassert>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

int main() {
    constexpr double sample_rate_sps = 1'024'000.0;
    constexpr double center_frequency_hz = 100'000'000.0;
    constexpr double tone_offset_hz = 128'000.0;
    constexpr std::size_t fft_size = 1024;

    std::vector<std::complex<float>> samples(fft_size * 4U);
    double phase = 0.0;
    const double phase_step = 2.0 * std::numbers::pi * tone_offset_hz / sample_rate_sps;
    for (auto& sample : samples) {
        sample = {0.05f * static_cast<float>(std::cos(phase * 0.13)), 0.05f * static_cast<float>(std::sin(phase * 0.11))};
        phase += phase_step;
        sample += std::complex<float>(static_cast<float>(std::cos(phase)), static_cast<float>(std::sin(phase)));
    }

    sdr::dsp::spectrum::OverlapPsdProcessor processor({.fft_size = fft_size, .hop_size = fft_size / 2U, .average_count = 2U});
    const auto frames = processor.process(samples, center_frequency_hz, sample_rate_sps);
    assert(!frames.empty());

    sdr::platform::telemetry::TelemetryBus telemetry_bus;
    sdr::detection::core::DetectorRuntime runtime(&telemetry_bus);
    runtime.add_detector(std::make_unique<sdr::detection::fixed_threshold::FixedThresholdDetector>());
    runtime.add_detector(std::make_unique<sdr::detection::ca_cfar::CaCfarDetector>());

    const auto result = runtime.process(frames.front(), {
        .frame_index = 1,
        .center_frequency_hz = center_frequency_hz,
        .sample_rate_sps = sample_rate_sps,
    });

    assert(!result.events.empty());
    bool found_near_tone = false;
    for (const auto& event : result.events) {
        if (std::abs(event.absolute_frequency_hz - (center_frequency_hz + tone_offset_hz)) <= frames.front().bin_width_hz * 2.0) {
            found_near_tone = true;
            assert(event.snr_db > 6.0f);
        }
    }
    assert(found_near_tone);
    assert(result.traces.size() >= 2U);
    assert(telemetry_bus.size() > 0U);
    return 0;
}
