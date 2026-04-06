#pragma once

#include "sdr/platform/config/app_config.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/streaming/core/stream_types.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace sdr::platform::support {

class SupportBundleExporter {
public:
    struct SupportBundleModel {
        std::string bundle_name {"support-bundle"};
        std::string application_name {"sdr-platform"};
        std::string application_version {"0.4.0"};
        sdr::platform::config::AppConfig config {};
        std::optional<sdr::streaming::core::StreamSnapshot> session_snapshot;
        std::vector<sdr::platform::telemetry::TelemetryEvent> telemetry_events;
        std::map<std::string, std::string> environment;
        std::vector<std::string> notes;
    };

    struct ExportResult {
        std::filesystem::path bundle_root;
        std::filesystem::path summary_path;
        std::filesystem::path config_path;
        std::filesystem::path session_snapshot_path;
        std::filesystem::path telemetry_path;
        std::filesystem::path environment_path;
        std::filesystem::path manifest_path;
    };

    struct Manifest {
        int schema_version {0};
        std::unordered_map<std::string, std::string> entries;
    };

    static ExportResult export_bundle(const SupportBundleModel& model, const std::filesystem::path& output_root) {
        const auto bundle_root = output_root / sanitize_name(model.bundle_name);
        std::filesystem::create_directories(bundle_root);

        ExportResult result;
        result.bundle_root = bundle_root;
        result.summary_path = bundle_root / "summary.txt";
        result.config_path = bundle_root / "config.txt";
        result.session_snapshot_path = bundle_root / "session_snapshot.txt";
        result.telemetry_path = bundle_root / "telemetry.log";
        result.environment_path = bundle_root / "environment.txt";
        result.manifest_path = bundle_root / "bundle_manifest.txt";

        write_text_atomic(result.summary_path, render_summary(model));
        write_text_atomic(result.config_path, render_config(model.config));
        write_text_atomic(result.session_snapshot_path, render_snapshot(model.session_snapshot));
        write_text_atomic(result.telemetry_path, render_telemetry(model.telemetry_events));
        write_text_atomic(result.environment_path, render_environment(model.environment));

        std::ostringstream manifest;
        manifest << "schema_version=1\n";
        manifest << "application_name=" << model.application_name << '\n';
        manifest << "application_version=" << model.application_version << '\n';
        manifest << "summary=summary.txt\n";
        manifest << "config=config.txt\n";
        manifest << "session_snapshot=session_snapshot.txt\n";
        manifest << "telemetry=telemetry.log\n";
        manifest << "environment=environment.txt\n";
        manifest << "sha256_summary=" << pseudo_sha256(result.summary_path) << '\n';
        manifest << "sha256_config=" << pseudo_sha256(result.config_path) << '\n';
        manifest << "sha256_session_snapshot=" << pseudo_sha256(result.session_snapshot_path) << '\n';
        manifest << "sha256_telemetry=" << pseudo_sha256(result.telemetry_path) << '\n';
        manifest << "sha256_environment=" << pseudo_sha256(result.environment_path) << '\n';
        write_text_atomic(result.manifest_path, manifest.str());
        return result;
    }

    static Manifest load_manifest(const std::filesystem::path& manifest_path) {
        std::ifstream in(manifest_path);
        if (!in) throw std::runtime_error("failed to open support bundle manifest");

        Manifest manifest;
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            const auto pos = line.find('=');
            if (pos == std::string::npos || pos == 0U) {
                throw std::runtime_error("invalid support bundle manifest entry");
            }
            manifest.entries.emplace(line.substr(0, pos), line.substr(pos + 1U));
        }

        const auto it = manifest.entries.find("schema_version");
        if (it == manifest.entries.end()) throw std::runtime_error("support bundle manifest missing schema_version");
        manifest.schema_version = std::stoi(it->second);
        if (manifest.schema_version != 1) throw std::runtime_error("unsupported support bundle manifest schema_version");
        return manifest;
    }

    static bool verify_bundle(const std::filesystem::path& bundle_root, std::string* reason = nullptr) {
        try {
            const auto manifest = load_manifest(bundle_root / "bundle_manifest.txt");
            const char* keys[] = {"summary", "config", "session_snapshot", "telemetry", "environment"};
            for (const auto* key : keys) {
                const auto path_it = manifest.entries.find(key);
                if (path_it == manifest.entries.end()) return fail_verify(reason, std::string("missing manifest key: ") + key);
                const auto full_path = bundle_root / path_it->second;
                if (!std::filesystem::exists(full_path)) return fail_verify(reason, std::string("missing bundle file: ") + full_path.string());
                const auto hash_it = manifest.entries.find(std::string("sha256_") + key);
                if (hash_it == manifest.entries.end()) return fail_verify(reason, std::string("missing hash for ") + key);
                if (pseudo_sha256(full_path) != hash_it->second) return fail_verify(reason, std::string("hash mismatch for ") + key);
            }
            return true;
        } catch (const std::exception& ex) {
            return fail_verify(reason, ex.what());
        }
    }

private:
    static std::string sanitize_name(std::string_view name) {
        std::string out;
        out.reserve(name.size());
        for (const char ch : name) {
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_') {
                out.push_back(ch);
            } else {
                out.push_back('_');
            }
        }
        return out.empty() ? std::string("support-bundle") : out;
    }

    static std::string render_summary(const SupportBundleModel& model) {
        std::ostringstream out;
        out << "application=" << model.application_name << '\n';
        out << "version=" << model.application_version << '\n';
        out << "telemetry_events=" << model.telemetry_events.size() << '\n';
        out << "has_session_snapshot=" << (model.session_snapshot.has_value() ? "true" : "false") << '\n';
        out << "environment_entries=" << model.environment.size() << '\n';
        out << "notes=" << model.notes.size() << '\n';
        for (const auto& note : model.notes) out << "note=" << note << '\n';
        return out.str();
    }

    static std::string render_config(const sdr::platform::config::AppConfig& config) {
        std::ostringstream out;
        out << "default_backend=" << config.default_backend << '\n';
        out << "default_center_frequency_hz=" << config.default_center_frequency_hz << '\n';
        out << "default_sample_rate_sps=" << config.default_sample_rate_sps << '\n';
        out << "default_bandwidth_hz=" << config.default_bandwidth_hz << '\n';
        out << "stream_buffer_capacity=" << config.stream_buffer_capacity << '\n';
        out << "stream_read_batch_size=" << config.stream_read_batch_size << '\n';
        return out.str();
    }

    static std::string render_snapshot(const std::optional<sdr::streaming::core::StreamSnapshot>& snapshot) {
        std::ostringstream out;
        if (!snapshot.has_value()) {
            out << "present=false\n";
            return out.str();
        }
        out << "present=true\n";
        out << "state=" << state_to_string(snapshot->state) << '\n';
        out << "device_id=" << snapshot->device_id << '\n';
        out << "total_samples_read=" << snapshot->total_samples_read << '\n';
        out << "packet_count=" << snapshot->packet_count << '\n';
        out << "dropped_samples_total=" << snapshot->dropped_samples_total << '\n';
        out << "overflow_count=" << snapshot->overflow_count << '\n';
        out << "last_hardware_timestamp=" << snapshot->last_hardware_timestamp << '\n';
        out << "restart_count=" << snapshot->restart_count << '\n';
        return out.str();
    }

    static std::string render_telemetry(const std::vector<sdr::platform::telemetry::TelemetryEvent>& events) {
        std::ostringstream out;
        for (const auto& event : events) {
            out << event.sequence << '\t' << event.component << '\t' << event.name << '\t' << event.message << '\n';
        }
        return out.str();
    }

    static std::string render_environment(const std::map<std::string, std::string>& environment) {
        std::ostringstream out;
        for (const auto& [key, value] : environment) out << key << '=' << value << '\n';
        return out.str();
    }

    static std::string state_to_string(sdr::streaming::core::StreamSessionState state) {
        switch (state) {
            case sdr::streaming::core::StreamSessionState::created: return "created";
            case sdr::streaming::core::StreamSessionState::device_open: return "device_open";
            case sdr::streaming::core::StreamSessionState::streaming: return "streaming";
            case sdr::streaming::core::StreamSessionState::stopped: return "stopped";
            case sdr::streaming::core::StreamSessionState::error: return "error";
        }
        return "unknown";
    }

    static void write_text_atomic(const std::filesystem::path& path, const std::string& content) {
        const auto tmp = path.string() + ".tmp";
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("failed to open support bundle output file");
        out << content;
        out.close();
        std::error_code ec;
        std::filesystem::rename(tmp, path, ec);
        if (ec) {
            std::filesystem::remove(path, ec);
            ec.clear();
            std::filesystem::rename(tmp, path, ec);
        }
        if (ec) throw std::runtime_error("failed to atomically publish support bundle file");
    }

    static bool fail_verify(std::string* reason, std::string_view text) {
        if (reason != nullptr) *reason = std::string(text);
        return false;
    }

    static std::string pseudo_sha256(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error("failed to open support bundle file for hashing");
        std::uint64_t hash = 1469598103934665603ull;
        char ch = 0;
        while (in.get(ch)) {
            hash ^= static_cast<unsigned char>(ch);
            hash *= 1099511628211ull;
        }
        std::ostringstream out;
        out << std::hex << hash;
        return out.str();
    }
};

} // namespace sdr::platform::support
