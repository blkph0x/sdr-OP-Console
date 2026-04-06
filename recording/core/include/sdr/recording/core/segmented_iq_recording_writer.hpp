#pragma once

#include "sdr/recording/core/iq_recording_writer.hpp"

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace sdr::recording::core {

struct RecordingSegmentIndexEntry {
    std::size_t segment_index {0};
    std::string iq_file_name;
    std::size_t packets_written {0};
    std::size_t samples_written {0};
    std::uint64_t first_timestamp {0};
    std::uint64_t last_timestamp {0};
};

class SegmentedIqRecordingWriter {
public:
    SegmentedIqRecordingWriter(std::filesystem::path directory, RecordingManifest base_manifest, std::size_t max_packets_per_segment)
        : directory_(std::move(directory)),
          base_manifest_(std::move(base_manifest)),
          max_packets_per_segment_(max_packets_per_segment == 0 ? 1 : max_packets_per_segment) {
        std::filesystem::create_directories(directory_);
        open_next_segment();
    }

    void append_packet(const sdr::streaming::core::StreamPacket& packet) {
        if (current_packets_ >= max_packets_per_segment_) {
            finalize_current_segment();
            open_next_segment();
        }
        current_writer_->append_packet(packet);
        current_packets_ += 1;
        current_samples_ += packet.metadata.sample_count;
        if (current_first_timestamp_ == 0U) {
            current_first_timestamp_ = packet.metadata.first_sample_timestamp;
        }
        current_last_timestamp_ = packet.metadata.last_sample_timestamp;
    }

    void finalize() {
        finalize_current_segment();
        std::ofstream out(directory_ / "segment_index.txt", std::ios::out | std::ios::trunc);
        for (const auto& entry : index_) {
            out << "segment_index=" << entry.segment_index << '\n';
            out << "iq_file_name=" << entry.iq_file_name << '\n';
            out << "packets_written=" << entry.packets_written << '\n';
            out << "samples_written=" << entry.samples_written << '\n';
            out << "first_timestamp=" << entry.first_timestamp << '\n';
            out << "last_timestamp=" << entry.last_timestamp << '\n';
            out << "---\n";
        }
    }

    [[nodiscard]] const std::vector<RecordingSegmentIndexEntry>& index() const noexcept { return index_; }

private:
    void open_next_segment() {
        RecordingManifest manifest = base_manifest_;
        manifest.iq_file_name = "capture_" + std::to_string(index_.size()) + ".iqf32";
        current_writer_ = std::make_unique<IqRecordingWriter>(directory_, manifest);
        current_packets_ = 0;
        current_samples_ = 0;
        current_first_timestamp_ = 0;
        current_last_timestamp_ = 0;
    }

    void finalize_current_segment() {
        if (current_writer_ == nullptr || current_packets_ == 0U) {
            return;
        }
        current_writer_->flush_manifest();
        index_.push_back({
            .segment_index = index_.size(),
            .iq_file_name = current_writer_->manifest().iq_file_name,
            .packets_written = current_packets_,
            .samples_written = current_samples_,
            .first_timestamp = current_first_timestamp_,
            .last_timestamp = current_last_timestamp_,
        });
        current_writer_.reset();
    }

    std::filesystem::path directory_;
    RecordingManifest base_manifest_;
    std::size_t max_packets_per_segment_ {1};
    std::size_t current_packets_ {0};
    std::size_t current_samples_ {0};
    std::uint64_t current_first_timestamp_ {0};
    std::uint64_t current_last_timestamp_ {0};
    std::unique_ptr<IqRecordingWriter> current_writer_;
    std::vector<RecordingSegmentIndexEntry> index_;
};

} // namespace sdr::recording::core
