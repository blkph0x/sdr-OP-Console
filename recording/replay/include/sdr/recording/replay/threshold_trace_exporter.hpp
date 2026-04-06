#pragma once

#include "sdr/detection/core/detector_runtime.hpp"
#include "sdr/dsp/spectrum/overlap_psd_processor.hpp"

#include <filesystem>
#include <fstream>
#include <string>

namespace sdr::recording::replay {

class ThresholdTraceExporter {
public:
    static void export_csv(
        const std::filesystem::path& path,
        const sdr::detection::core::DetectionResult& result,
        std::uint64_t frame_index) {
        std::ofstream out(path, std::ios::out | std::ios::app);
        const bool has_header = std::filesystem::exists(path) && std::filesystem::file_size(path) > 0;
        if (!has_header) {
            out << "frame_index,detector_id,bin_index,threshold_db\n";
        }
        for (const auto& trace : result.traces) {
            for (std::size_t i = 0; i < trace.threshold_db.size(); ++i) {
                out << frame_index << ',' << trace.detector_id << ',' << i << ',' << trace.threshold_db[i] << '\n';
            }
        }
    }
};

} // namespace sdr::recording::replay
