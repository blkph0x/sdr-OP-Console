#include "sdr/recording/replay/threshold_trace_exporter.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const auto path = fs::temp_directory_path() / "sdr_threshold_trace_test.csv";
    fs::remove(path);

    sdr::detection::core::DetectionResult result;
    result.traces.push_back({"det-a", {-30.0f, -31.0f, -32.0f}});
    sdr::recording::replay::ThresholdTraceExporter::export_csv(path, result, 7);

    std::ifstream in(path);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    assert(content.find("frame_index,detector_id,bin_index,threshold_db") != std::string::npos);
    assert(content.find("7,det-a,2,-32") != std::string::npos);
    return 0;
}
