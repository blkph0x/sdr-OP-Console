#include "sdr/detection/interop/preset_c_api.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <string>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "detector_preset_bridge_test.txt";

    SdrDetectorPresetC preset{};
    preset.struct_size = sizeof(SdrDetectorPresetC);
    preset.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::snprintf(preset.name, sizeof(preset.name), "%s", "Bridge Preset");
    std::snprintf(preset.detector_id, sizeof(preset.detector_id), "%s", "ca_cfar");
    preset.enabled = 1;

    SdrDetectorParameterC parameters[2]{};
    parameters[0].struct_size = sizeof(SdrDetectorParameterC);
    parameters[0].abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    parameters[1].struct_size = sizeof(SdrDetectorParameterC);
    parameters[1].abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::snprintf(parameters[0].key, sizeof(parameters[0].key), "%s", "threshold_offset_db");
    std::snprintf(parameters[0].value, sizeof(parameters[0].value), "%s", "8.5");
    std::snprintf(parameters[1].key, sizeof(parameters[1].key), "%s", "guard_cells");
    std::snprintf(parameters[1].value, sizeof(parameters[1].value), "%s", "2");

    assert(sdr_detector_preset_save(path.string().c_str(), &preset, parameters, 2) == SDR_DETECTOR_BRIDGE_OK);

    SdrDetectorPresetC loaded{};
    loaded.struct_size = sizeof(SdrDetectorPresetC);
    loaded.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    SdrDetectorParameterC loaded_params[4]{};
    loaded_params[0].struct_size = sizeof(SdrDetectorParameterC);
    loaded_params[0].abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::size_t loaded_count = 0;
    assert(sdr_detector_preset_load(path.string().c_str(), &loaded, loaded_params, 4, &loaded_count) == SDR_DETECTOR_BRIDGE_OK);
    assert(std::string(loaded.name) == "Bridge Preset");
    assert(std::string(loaded.detector_id) == "ca_cfar");
    assert(loaded.enabled == 1);
    assert(loaded_count == 2);
    assert(loaded.abi_version == SDR_DETECTOR_BRIDGE_ABI_VERSION);

    SdrDetectorPresetC bad_preset{};
    bad_preset.struct_size = sizeof(SdrDetectorPresetC) - 1;
    bad_preset.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    assert(sdr_detector_preset_save(path.string().c_str(), &bad_preset, parameters, 2) == SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
    assert(std::string(sdr_detector_bridge_last_error_message()) == "abi mismatch");

    assert(sdr_detector_preset_load(nullptr, &loaded, loaded_params, 4, &loaded_count) == SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
    assert(std::string(sdr_detector_bridge_last_error_message()) == "invalid argument");
    return 0;
}
