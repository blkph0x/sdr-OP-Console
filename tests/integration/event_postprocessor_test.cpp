#include "sdr/detection/postprocess/event_postprocessor.hpp"

#include <cassert>
#include <vector>

int main() {
    sdr::detection::postprocess::EventPostprocessor processor({.cooldown_frames = 2, .frequency_merge_bins = 2, .min_confidence = 0.20f});

    std::vector<sdr::detection::core::DetectionEvent> frame1 {
        {.detector_id = "fixed", .bin_index = 100, .absolute_frequency_hz = 10.0, .snr_db = 12.0f, .confidence = 0.60f},
        {.detector_id = "fixed", .bin_index = 101, .absolute_frequency_hz = 11.0, .snr_db = 14.0f, .confidence = 0.70f},
        {.detector_id = "fixed", .bin_index = 200, .absolute_frequency_hz = 20.0, .snr_db = 3.0f, .confidence = 0.10f},
    };

    auto summary1 = processor.process(frame1, 1);
    assert(summary1.accepted_events.size() == 1);
    assert(summary1.suppressed_events == 1);
    assert(summary1.accepted_events.front().bin_index == 101);

    std::vector<sdr::detection::core::DetectionEvent> frame2 {
        {.detector_id = "fixed", .bin_index = 100, .absolute_frequency_hz = 10.0, .snr_db = 16.0f, .confidence = 0.80f},
    };
    auto summary2 = processor.process(frame2, 2);
    assert(summary2.accepted_events.empty());
    assert(summary2.suppressed_events == 1);

    auto summary3 = processor.process(frame2, 4);
    assert(summary3.accepted_events.size() == 1);
    return 0;
}
