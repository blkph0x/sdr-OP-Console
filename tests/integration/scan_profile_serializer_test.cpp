#include "sdr/scanning/core/scan_profile_serializer.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
int main() {
    namespace fs = std::filesystem;
    const fs::path path = fs::temp_directory_path() / "sdr_scan_profile.profile";
    sdr::scanning::core::ScanProfile profile; profile.profile_name = "Airband sweep"; profile.ranges.push_back({118e6, 120e6, 25e3, 3}); profile.ranges.push_back({136e6, 138e6, 12.5e3, 2});
    sdr::scanning::core::ScanProfileSerializer::save_file(path, profile);
    const auto loaded = sdr::scanning::core::ScanProfileSerializer::load_file(path);
    assert(loaded.profile_name == profile.profile_name);
    assert(loaded.ranges.size() == 2U);
    assert(loaded.ranges[0].start_hz == 118e6);
    assert(loaded.ranges[1].step_hz == 12.5e3);
    std::cout << "scan profile serializer test passed\n";
    return 0;
}
