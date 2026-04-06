#include "sdr/detection/interop/preset_c_api.hpp"

#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <string_view>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "detector_graph_test.txt";

    SdrDetectorGraphC graph{};
    graph.struct_size = sizeof(SdrDetectorGraphC);
    graph.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::snprintf(graph.name, sizeof(graph.name), "%s", "baseline-graph");

    std::array<SdrDetectorPresetC, 2> nodes{};
    for (auto& node : nodes) {
        node.struct_size = sizeof(SdrDetectorPresetC);
        node.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    }
    std::snprintf(nodes[0].name, sizeof(nodes[0].name), "%s", "Threshold");
    std::snprintf(nodes[0].detector_id, sizeof(nodes[0].detector_id), "%s", "fixed-threshold");
    nodes[0].enabled = 1;
    std::snprintf(nodes[1].name, sizeof(nodes[1].name), "%s", "CFAR");
    std::snprintf(nodes[1].detector_id, sizeof(nodes[1].detector_id), "%s", "ca-cfar");
    nodes[1].enabled = 1;

    std::array<SdrDetectorParameterC, 3> params{};
    for (auto& p : params) {
        p.struct_size = sizeof(SdrDetectorParameterC);
        p.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    }
    std::snprintf(params[0].key, sizeof(params[0].key), "%s", "threshold_db");
    std::snprintf(params[0].value, sizeof(params[0].value), "%s", "8.0");
    std::snprintf(params[1].key, sizeof(params[1].key), "%s", "training_cells");
    std::snprintf(params[1].value, sizeof(params[1].value), "%s", "8");
    std::snprintf(params[2].key, sizeof(params[2].key), "%s", "guard_cells");
    std::snprintf(params[2].value, sizeof(params[2].value), "%s", "2");
    std::array<size_t, 2> node_param_counts{1, 2};

    assert(sdr_detector_graph_save(path.string().c_str(), &graph, nodes.data(), params.data(), node_param_counts.data(), nodes.size(), params.size()) == SDR_DETECTOR_BRIDGE_OK);

    SdrDetectorGraphC loaded_graph{};
    loaded_graph.struct_size = sizeof(SdrDetectorGraphC);
    loaded_graph.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::array<SdrDetectorPresetC, 4> loaded_nodes{};
    loaded_nodes[0].struct_size = sizeof(SdrDetectorPresetC);
    loaded_nodes[0].abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::array<SdrDetectorParameterC, 8> loaded_params{};
    loaded_params[0].struct_size = sizeof(SdrDetectorParameterC);
    loaded_params[0].abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    std::array<size_t, 4> loaded_node_param_counts{};
    size_t loaded_node_count = 0;
    size_t loaded_param_count = 0;

    assert(sdr_detector_graph_load(path.string().c_str(), &loaded_graph, loaded_nodes.data(), loaded_nodes.size(), loaded_params.data(), loaded_params.size(), &loaded_node_count, &loaded_param_count, loaded_node_param_counts.data()) == SDR_DETECTOR_BRIDGE_OK);
    assert(std::string_view(loaded_graph.name) == "baseline-graph");
    assert(loaded_node_count == 2);
    assert(std::string_view(loaded_nodes[0].detector_id) == "fixed-threshold");
    assert(std::string_view(loaded_nodes[1].detector_id) == "ca-cfar");
    assert(loaded_node_param_counts[0] == 1);
    assert(loaded_node_param_counts[1] == 2);
    assert(loaded_param_count == 3);

    SdrDetectorGraphC bad_graph{};
    bad_graph.struct_size = sizeof(SdrDetectorGraphC) - 1;
    bad_graph.abi_version = SDR_DETECTOR_BRIDGE_ABI_VERSION;
    assert(sdr_detector_graph_save(path.string().c_str(), &bad_graph, nodes.data(), params.data(), node_param_counts.data(), nodes.size(), params.size()) == SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);

    std::filesystem::remove(path);
    return 0;
}
