#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>
#include <vector>

int main() {
    const auto preset_path = std::filesystem::temp_directory_path() / "sdr_event_history_preset.txt";
    const auto annotation_path = std::filesystem::temp_directory_path() / "sdr_annotations.tsv";
    {
        std::ofstream out(preset_path);
        out << "name=History\n";
        out << "detector_id=fixed-threshold\n";
        out << "enabled=true\n";
        out << "param.threshold_db=-120\n";
        out << "param.min_snr_db=0\n";
    }

    unsigned long long handle = 0;
    assert(sdr_session_create_fake("fake-history", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(sdr_session_apply_detector_preset_file(handle, preset_path.string().c_str()) == 0);
    assert(sdr_session_start(handle) == 0);

    for (int i = 0; i < 16; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
        SdrSessionPacketInfoC packet{};
        assert(sdr_session_read_packet(handle, &packet) == 0);
    }

    std::vector<SdrHistoricalDetectionEventC> history(128);
    size_t history_count = 0;
    assert(sdr_session_get_event_history(handle, history.data(), history.size(), &history_count) == 0);
    assert(history_count > 0);
    assert(history[0].event.absolute_frequency_hz > 0.0);

    const auto last = history[history_count - 1];
    assert(sdr_session_add_annotation(handle,
                                     "peak-interest",
                                     "Investigate recurring peak",
                                     last.event.absolute_frequency_hz,
                                     last.event.bin_index,
                                     last.event.power_db,
                                     last.frame_index) == 0);

    std::vector<SdrAnnotationC> annotations(16);
    size_t annotation_count = 0;
    assert(sdr_session_get_annotations(handle, annotations.data(), annotations.size(), &annotation_count) == 0);
    assert(annotation_count == 1);
    assert(annotations[0].frequency_hz > 0.0);

    assert(sdr_session_save_annotations(handle, annotation_path.string().c_str()) == 0);
    assert(std::filesystem::exists(annotation_path));
    { std::ifstream check(annotation_path); std::string header; std::getline(check, header); assert(header == "SDR_ANNOTATIONS_V1"); }

    assert(sdr_session_destroy(handle) == 0);
    handle = 0;
    assert(sdr_session_create_fake("fake-history-reload", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(sdr_session_load_annotations(handle, annotation_path.string().c_str()) == 0);
    annotation_count = 0;
    assert(sdr_session_get_annotations(handle, annotations.data(), annotations.size(), &annotation_count) == 0);
    assert(annotation_count == 1);
    assert(annotations[0].annotation_id == 1);

    assert(sdr_session_destroy(handle) == 0);
    std::filesystem::remove(preset_path);
    std::filesystem::remove(annotation_path);
    return 0;
}
