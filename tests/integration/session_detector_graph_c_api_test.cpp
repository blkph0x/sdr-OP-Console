#include "sdr/streaming/interop/session_c_api.hpp"
#include "sdr/detection/interop/preset_c_api.hpp"

#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "session_detector_graph_test.txt";
    SdrDetectorGraphC graph{};
    std::snprintf(graph.name, sizeof(graph.name), "%s", "live-graph");
    std::array<SdrDetectorPresetC, 2> nodes{};
    std::snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "Threshold");
    std::snprintf(nodes[0].detector_id, sizeof(nodes[0].detector_id), "%s", "fixed-threshold");
    nodes[0].enabled = 1;
    std::snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "OS-CFAR");
    std::snprintf(nodes[1].detector_id, sizeof(nodes[1].detector_id), "%s", "os-cfar");
    nodes[1].enabled = 1;
    std::array<SdrDetectorParameterC, 3> params{};
    std::snprintf(params[0].key, sizeof(params[0].key), "%s", "threshold_db");
    std::snprintf(params[0].value, sizeof(params[0].value), "%s", "6.0");
    std::snprintf(params[1].key, sizeof(params[1].key), "%s", "training_cells");
    std::snprintf(params[1].value, sizeof(params[1].value), "%s", "8");
    std::snprintf(params[2].key, sizeof(params[2].key), "%s", "guard_cells");
    std::snprintf(params[2].value, sizeof(params[2].value), "%s", "2");
    std::array<size_t, 2> node_param_counts{1, 2};
    assert(sdr_detector_graph_save(path.string().c_str(), &graph, nodes.data(), params.data(), node_param_counts.data(), nodes.size(), params.size()) == 0);

    unsigned long long handle = 0;
    assert(sdr_session_create_fake("graph-session", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(sdr_session_start(handle) == 0);
    assert(sdr_session_apply_detector_graph_file(handle, path.string().c_str()) == 0);

    SdrActiveDetectorGraphC active_graph{};
    assert(sdr_session_get_active_detector_graph(handle, &active_graph) == 0);
    assert(std::string_view(active_graph.name) == "live-graph");
    assert(active_graph.node_count == 2);

    SdrSessionPacketInfoC packet{};
    assert(sdr_session_read_packet(handle, &packet) == 0);
    SdrLiveDetectionSummaryC summary{};
    assert(sdr_session_get_latest_detection_summary(handle, &summary) == 0);
    assert(summary.trace_count >= 1);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    std::filesystem::remove(path);
    return 0;
}
