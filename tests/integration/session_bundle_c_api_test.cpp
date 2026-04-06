#include "sdr/analytics/db/sqlite_store.hpp"
#include "sdr/analytics/interop/c_api.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_session_bundle_c_api.sqlite";
    const auto export_root = fs::temp_directory_path() / "sdr_session_bundle_c_api";
    fs::remove(db_path);
    fs::remove_all(export_root);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"session-capi", "fake0", "2026-04-02T00:00:00Z", 915e6, 1.0e6});
    store.insert_events("session-capi", 5, {
        {.detector_id = "os-cfar", .bin_index = 3, .absolute_frequency_hz = 915100000.0, .power_db = -12.0f, .threshold_db = -25.0f, .snr_db = 13.0f, .confidence = 0.91f},
    });
    store.replace_occupancy("session-capi", {
        {.bin_frequency_hz = 915100000.0, .hit_count = 4, .mean_power_db = -13.0f},
    });

    assert(sdr_export_session_bundle(db_path.string().c_str(), "session-capi", export_root.string().c_str(), nullptr) == 0);
    const auto bundle_dir = export_root / "session-capi";
    assert(fs::exists(bundle_dir / "session_report.md"));
    assert(fs::exists(bundle_dir / "session_report.json"));
    assert(fs::exists(bundle_dir / "bundle_manifest.txt"));

    std::ifstream in(bundle_dir / "bundle_manifest.txt");
    const std::string manifest((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    assert(manifest.find("session_id=session-capi") != std::string::npos);

    fs::remove(db_path);
    fs::remove_all(export_root);
    return 0;
}
