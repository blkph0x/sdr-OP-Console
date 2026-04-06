#include "sdr/platform/support/support_bundle_exporter.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const auto export_root = fs::temp_directory_path() / "sdr_support_bundle_export";
    std::error_code ec;
    fs::remove_all(export_root, ec);

    sdr::platform::support::SupportBundleExporter::SupportBundleModel model;
    model.bundle_name = "operator support bundle";
    model.application_name = "sdr-platform";
    model.application_version = "0.4.1";
    model.config.default_backend = "rtl";
    model.config.default_center_frequency_hz = 144800000.0;
    model.session_snapshot = sdr::streaming::core::StreamSnapshot {
        .state = sdr::streaming::core::StreamSessionState::streaming,
        .device_id = "rtl0",
        .total_samples_read = 4096,
        .packet_count = 4,
        .dropped_samples_total = 0,
        .overflow_count = 0,
        .last_hardware_timestamp = 123456,
        .restart_count = 1,
    };
    model.telemetry_events.push_back({"stream_started", "session", "stream entered running state", 1});
    model.telemetry_events.push_back({"detector_run", "detector", "fixed-threshold completed", 2});
    model.environment["os"] = "windows";
    model.environment["arch"] = "x64";
    model.notes.push_back("captured after unexpected restart");

    const auto result = sdr::platform::support::SupportBundleExporter::export_bundle(model, export_root);
    assert(fs::exists(result.bundle_root));
    assert(fs::exists(result.summary_path));
    assert(fs::exists(result.config_path));
    assert(fs::exists(result.session_snapshot_path));
    assert(fs::exists(result.telemetry_path));
    assert(fs::exists(result.environment_path));
    assert(fs::exists(result.manifest_path));

    std::string reason;
    assert(sdr::platform::support::SupportBundleExporter::verify_bundle(result.bundle_root, &reason));

    {
        std::ofstream out(result.telemetry_path, std::ios::app);
        out << "tamper\n";
    }
    assert(!sdr::platform::support::SupportBundleExporter::verify_bundle(result.bundle_root, &reason));
    assert(reason.find("hash mismatch") != std::string::npos);
    return 0;
}
