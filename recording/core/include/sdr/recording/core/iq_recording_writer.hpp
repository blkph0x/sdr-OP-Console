#pragma once

#include "sdr/streaming/core/stream_types.hpp"

#include <complex>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace sdr::recording::core {

struct RecordingManifest {
    static constexpr int schema_version = 1;
    std::string session_id;
    std::string device_id;
    double center_frequency_hz {0.0};
    double sample_rate_sps {0.0};
    std::size_t packets_written {0};
    std::size_t samples_written {0};
    std::size_t dropped_samples {0};
    std::string iq_file_name;

    [[nodiscard]] std::string to_text() const {
        std::ostringstream out;
        out << "schema_version=" << schema_version << '\n';
        out << "session_id=" << session_id << '\n';
        out << "device_id=" << device_id << '\n';
        out << "center_frequency_hz=" << center_frequency_hz << '\n';
        out << "sample_rate_sps=" << sample_rate_sps << '\n';
        out << "packets_written=" << packets_written << '\n';
        out << "samples_written=" << samples_written << '\n';
        out << "dropped_samples=" << dropped_samples << '\n';
        out << "iq_file_name=" << iq_file_name << '\n';
        return out.str();
    }
};

class IqRecordingWriter {
public:
    IqRecordingWriter(std::filesystem::path directory, RecordingManifest manifest)
        : directory_(std::move(directory)), manifest_(std::move(manifest)) {
        std::filesystem::create_directories(directory_);
        iq_path_ = directory_ / manifest_.iq_file_name;
        stream_.open(iq_path_, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!stream_.is_open()) {
            throw std::runtime_error("failed to open IQ recording output");
        }
    }

    void append_packet(const sdr::streaming::core::StreamPacket& packet) {
        for (const auto& sample : packet.samples.span()) {
            const float i = sample.real();
            const float q = sample.imag();
            stream_.write(reinterpret_cast<const char*>(&i), sizeof(float));
            stream_.write(reinterpret_cast<const char*>(&q), sizeof(float));
        }
        manifest_.packets_written += 1U;
        manifest_.samples_written += packet.metadata.sample_count;
        manifest_.dropped_samples += packet.metadata.dropped_samples;
    }

    void flush_manifest() {
        stream_.flush();
        const auto manifest_path = directory_ / "manifest.txt";
        const auto temp_path = directory_ / "manifest.txt.tmp";
        std::ofstream manifest_file(temp_path, std::ios::out | std::ios::trunc);
        if (!manifest_file.is_open()) {
            throw std::runtime_error("failed to write recording manifest");
        }
        manifest_file << manifest_.to_text();
        manifest_file.close();
        std::error_code ec;
        std::filesystem::rename(temp_path, manifest_path, ec);
        if (ec) {
            std::filesystem::remove(manifest_path, ec);
            ec.clear();
            std::filesystem::rename(temp_path, manifest_path, ec);
        }
        if (ec) {
            throw std::runtime_error("failed to atomically publish recording manifest");
        }
    }

    [[nodiscard]] const RecordingManifest& manifest() const noexcept { return manifest_; }
    [[nodiscard]] const std::filesystem::path& iq_path() const noexcept { return iq_path_; }

private:
    std::filesystem::path directory_;
    std::filesystem::path iq_path_;
    RecordingManifest manifest_;
    std::ofstream stream_;
};

} // namespace sdr::recording::core
