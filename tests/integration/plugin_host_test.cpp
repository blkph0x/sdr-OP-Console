#include "sdr/plugins/host/plugin_host.hpp"
#include "sdr/plugins/samples/peak_marker_plugin.hpp"
#include "sdr/dsp/spectrum/psd_estimator.hpp"

#include <cassert>
#include <complex>
#include <memory>
#include <vector>

int main() {
    sdr::platform::telemetry::TelemetryBus telemetry;
    sdr::plugins::host::PluginHost host(&telemetry);
    const auto result = host.register_detector_plugin(std::make_shared<sdr::plugins::samples::PeakMarkerPlugin>());
    assert(result.loaded);
    auto detector = host.create_detector("sample.peak_marker");

    sdr::dsp::spectrum::SpectrumFrame frame;
    frame.center_frequency_hz = 100e6;
    frame.sample_rate_sps = 1e6;
    frame.power_db = {-70.0f, -60.0f, -10.0f, -55.0f};
    frame.mean_noise_floor_db = -65.0f;

    const auto detection = detector->process(frame, {});
    assert(detection.events.size() == 1U);
    assert(detection.events.front().bin_index == 2U);
    return 0;
}
