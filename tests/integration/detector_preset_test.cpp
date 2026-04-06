#include "sdr/detection/presets/detector_preset.hpp"

#include <cassert>
#include <string>

int main() {
    sdr::detection::presets::DetectorPreset preset;
    preset.name = "Airband Scan";
    preset.detector_id = "ca-cfar";
    preset.enabled = true;
    preset.parameters["threshold_offset_db"] = "8.0";
    preset.parameters["guard_cells"] = "2";

    auto serialized = preset.serialize_text();
    auto parsed = sdr::detection::presets::DetectorPreset::parse_text(serialized);

    assert(parsed.name == preset.name);
    assert(parsed.detector_id == preset.detector_id);
    assert(parsed.enabled == preset.enabled);
    assert(parsed.parameters.at("threshold_offset_db") == "8.0");
    return 0;
}
