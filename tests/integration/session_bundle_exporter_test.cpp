#include "sdr/analytics/db/sqlite_store.hpp"
#include "sdr/analytics/reports/session_bundle_exporter.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_session_bundle_export.sqlite";
    const auto export_root = fs::temp_directory_path() / "sdr_session_bundle_export";
    const auto annotations_path = fs::temp_directory_path() / "sdr_session_bundle_annotations.tsv";
    fs::remove(db_path);
    fs::remove_all(export_root);
    fs::remove(annotations_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"session-bundle", "rtl0", "2026-04-02T00:00:00Z", 100e6, 2.4e6});
    store.insert_events("session-bundle", 1, {
        {.detector_id = "fixed-threshold", .bin_index = 10, .absolute_frequency_hz = 100100000.0, .power_db = -20.0f, .threshold_db = -35.0f, .snr_db = 15.0f, .confidence = 0.95f},
        {.detector_id = "ca-cfar", .bin_index = 12, .absolute_frequency_hz = 100200000.0, .power_db = -18.0f, .threshold_db = -34.0f, .snr_db = 16.0f, .confidence = 0.97f},
    });
    store.replace_occupancy("session-bundle", {
        {.bin_frequency_hz = 100100000.0, .hit_count = 3, .mean_power_db = -21.5f},
        {.bin_frequency_hz = 100200000.0, .hit_count = 2, .mean_power_db = -19.0f},
    });

    {
        std::ofstream out(annotations_path);
        out << "SDR_ANNOTATIONS_V1\n";
        out << "1\t1\tCarrier\tStrong carrier seen\t100100000\t10\t-20.0\n";
    }

    const auto result = sdr::analytics::reports::SessionBundleExporter::export_bundle(store, "session-bundle", export_root, annotations_path);
    assert(fs::exists(result.bundle_root));
    assert(fs::exists(result.markdown_report_path));
    assert(fs::exists(result.json_report_path));
    assert(fs::exists(result.csv_events_path));
    assert(fs::exists(result.timeline_csv_path));
    assert(fs::exists(result.occupancy_csv_path));
    assert(fs::exists(result.manifest_path));
    assert(fs::exists(result.copied_annotations_path));

    const auto markdown = [] (const fs::path& p) { std::ifstream in(p); return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()); }(result.markdown_report_path);
    const auto manifest = [] (const fs::path& p) { std::ifstream in(p); return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()); }(result.manifest_path);
    assert(markdown.find("# SDR Session Report") != std::string::npos);
    assert(markdown.find("Operator Annotations") != std::string::npos);
    assert(manifest.find("schema_version=2") != std::string::npos);
    assert(manifest.find("annotations_tsv=annotations.tsv") != std::string::npos);
    assert(manifest.find("sha256_markdown=") != std::string::npos);
    assert(sdr::analytics::reports::SessionBundleExporter::verify_bundle(result.bundle_root));

    {
        std::ofstream out(result.text_summary_path, std::ios::app);
        out << "tamper";
    }
    std::string reason;
    assert(!sdr::analytics::reports::SessionBundleExporter::verify_bundle(result.bundle_root, &reason));
    assert(reason.find("hash mismatch") != std::string::npos);

    fs::remove(db_path);
    fs::remove_all(export_root);
    fs::remove(annotations_path);
    return 0;
}
