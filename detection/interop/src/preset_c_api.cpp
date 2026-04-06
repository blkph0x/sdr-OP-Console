#include "sdr/detection/interop/preset_c_api.hpp"

#include "sdr/detection/presets/detector_preset.hpp"
#include "sdr/detection/graphs/detector_graph.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace {
constexpr unsigned int kAbiVersion = SDR_DETECTOR_BRIDGE_ABI_VERSION;
std::mutex g_error_mutex;
std::string g_last_error_message;

int fail(int code, std::string message) {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    g_last_error_message = std::move(message);
    return code;
}
void clear_last_error() {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    g_last_error_message.clear();
}
const char* default_error_message(int code) {
    switch (code) {
        case SDR_DETECTOR_BRIDGE_OK: return "ok";
        case SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT: return "invalid argument";
        case SDR_DETECTOR_BRIDGE_ERROR_BUFFER_TOO_SMALL: return "buffer too small";
        case SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH: return "abi mismatch";
        case SDR_DETECTOR_BRIDGE_ERROR_IO: return "i/o failure";
        default: return "internal error";
    }
}
int fail_code(int code) { return fail(code, default_error_message(code)); }
void stamp_header(unsigned int& struct_size, unsigned int& abi_version, std::size_t expected_size) {
    struct_size = static_cast<unsigned int>(expected_size);
    abi_version = kAbiVersion;
}

template <typename T>
int validate_output_struct(T* ptr) {
    if (ptr == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
    if (ptr->struct_size != 0U && ptr->struct_size < sizeof(T)) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
    if (ptr->abi_version != 0U && ptr->abi_version != kAbiVersion) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
    return SDR_DETECTOR_BRIDGE_OK;
}

template <typename T>
int validate_output_array(T* ptr, std::size_t max_rows) {
    if (ptr == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
    if (max_rows == 0) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_BUFFER_TOO_SMALL);
    return validate_output_struct(ptr);
}

void copy_text(const std::string& source, char* destination, std::size_t capacity) {
    if (destination == nullptr || capacity == 0) return;
    const auto count = std::min(source.size(), capacity - 1);
    std::memcpy(destination, source.data(), count);
    destination[count] = '\0';
}

sdr::detection::presets::DetectorPreset to_native_preset(const SdrDetectorPresetC& preset,
                                                         const SdrDetectorParameterC* parameters,
                                                         std::size_t parameter_count) {
    sdr::detection::presets::DetectorPreset native;
    native.name = preset.name;
    native.detector_id = preset.detector_id;
    native.enabled = preset.enabled != 0;
    for (std::size_t i = 0; i < parameter_count; ++i) {
        native.parameters[parameters[i].key] = parameters[i].value;
    }
    return native;
}

void assign_parameter(const std::string& key, const std::string& value, SdrDetectorParameterC& out) {
    stamp_header(out.struct_size, out.abi_version, sizeof(SdrDetectorParameterC));
    copy_text(key, out.key, sizeof(out.key));
    copy_text(value, out.value, sizeof(out.value));
}

void assign_preset(const sdr::detection::presets::DetectorPreset& preset,
                   SdrDetectorPresetC& out_preset,
                   SdrDetectorParameterC* out_parameters,
                   std::size_t max_parameters,
                   std::size_t* out_parameter_count) {
    stamp_header(out_preset.struct_size, out_preset.abi_version, sizeof(SdrDetectorPresetC));
    copy_text(preset.name, out_preset.name, sizeof(out_preset.name));
    copy_text(preset.detector_id, out_preset.detector_id, sizeof(out_preset.detector_id));
    out_preset.enabled = preset.enabled ? 1 : 0;
    const auto count = std::min(max_parameters, preset.parameters.size());
    std::size_t i = 0;
    for (const auto& [key, value] : preset.parameters) {
        if (i >= count) break;
        assign_parameter(key, value, out_parameters[i]);
        ++i;
    }
    out_preset.parameter_count = i;
    if (out_parameter_count != nullptr) *out_parameter_count = i;
}

void assign_graph(const sdr::detection::graphs::DetectorGraph& graph, SdrDetectorGraphC& out_graph) {
    stamp_header(out_graph.struct_size, out_graph.abi_version, sizeof(SdrDetectorGraphC));
    copy_text(graph.name, out_graph.name, sizeof(out_graph.name));
    out_graph.node_count = graph.nodes.size();
}
}

extern "C" {

const char* sdr_detector_bridge_last_error_message(void) {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    return g_last_error_message.empty() ? "ok" : g_last_error_message.c_str();
}

int sdr_detector_preset_save(const char* path,
                             const SdrDetectorPresetC* preset,
                             const SdrDetectorParameterC* parameters,
                             size_t parameter_count) {
    clear_last_error();
    try {
        if (path == nullptr || preset == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
        if (preset->struct_size != 0U && preset->struct_size < sizeof(SdrDetectorPresetC)) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
        if (preset->abi_version != 0U && preset->abi_version != kAbiVersion) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
        if (parameter_count > 0 && parameters == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
        if (parameter_count > 0) {
            const auto rc = validate_output_struct(const_cast<SdrDetectorParameterC*>(parameters));
            if (rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        }
        const auto native = to_native_preset(*preset, parameters, parameter_count);
        sdr::detection::presets::DetectorPresetFileStore::save(std::filesystem::path(path), native);
        return SDR_DETECTOR_BRIDGE_OK;
    } catch (...) {
        return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INTERNAL);
    }
}

int sdr_detector_preset_load(const char* path,
                             SdrDetectorPresetC* out_preset,
                             SdrDetectorParameterC* out_parameters,
                             size_t max_parameters,
                             size_t* out_parameter_count) {
    clear_last_error();
    try {
        if (path == nullptr || out_parameter_count == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_output_struct(out_preset); rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        if (const auto rc = validate_output_array(out_parameters, max_parameters); rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        const auto preset = sdr::detection::presets::DetectorPresetFileStore::load(std::filesystem::path(path));
        assign_preset(preset, *out_preset, out_parameters, max_parameters, out_parameter_count);
        return SDR_DETECTOR_BRIDGE_OK;
    } catch (...) {
        if (out_parameter_count != nullptr) *out_parameter_count = 0;
        return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INTERNAL);
    }
}

int sdr_detector_graph_save(const char* path,
                            const SdrDetectorGraphC* graph,
                            const SdrDetectorPresetC* nodes,
                            const SdrDetectorParameterC* parameters,
                            const size_t* node_parameter_counts,
                            size_t node_count,
                            size_t parameter_count) {
    clear_last_error();
    try {
        if (path == nullptr || graph == nullptr || nodes == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
        if (graph->struct_size != 0U && graph->struct_size < sizeof(SdrDetectorGraphC)) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
        if (graph->abi_version != 0U && graph->abi_version != kAbiVersion) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH);
        if (node_count > 0) {
            const auto rc = validate_output_struct(const_cast<SdrDetectorPresetC*>(nodes));
            if (rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        }
        if (parameter_count > 0) {
            if (parameters == nullptr) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
            const auto rc = validate_output_struct(const_cast<SdrDetectorParameterC*>(parameters));
            if (rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        }
        sdr::detection::graphs::DetectorGraph native_graph;
        native_graph.name = graph->name;
        std::size_t param_offset = 0;
        for (std::size_t i = 0; i < node_count; ++i) {
            const auto node_param_count = node_parameter_counts != nullptr ? node_parameter_counts[i] : 0U;
            if (param_offset + node_param_count > parameter_count) return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
            native_graph.nodes.push_back(to_native_preset(nodes[i], parameters != nullptr ? parameters + param_offset : nullptr, node_param_count));
            param_offset += node_param_count;
        }
        sdr::detection::graphs::DetectorGraphFileStore::save(std::filesystem::path(path), native_graph);
        return SDR_DETECTOR_BRIDGE_OK;
    } catch (...) {
        return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INTERNAL);
    }
}

int sdr_detector_graph_load(const char* path,
                            SdrDetectorGraphC* out_graph,
                            SdrDetectorPresetC* out_nodes,
                            size_t max_nodes,
                            SdrDetectorParameterC* out_parameters,
                            size_t max_parameters,
                            size_t* out_node_count,
                            size_t* out_parameter_count,
                            size_t* out_node_parameter_counts) {
    clear_last_error();
    try {
        if (path == nullptr || out_node_count == nullptr || out_parameter_count == nullptr || out_node_parameter_counts == nullptr) {
            return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT);
        }
        if (const auto rc = validate_output_struct(out_graph); rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        if (const auto rc = validate_output_array(out_nodes, max_nodes); rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        if (const auto rc = validate_output_array(out_parameters, max_parameters); rc != SDR_DETECTOR_BRIDGE_OK) return rc;
        const auto graph = sdr::detection::graphs::DetectorGraphFileStore::load(std::filesystem::path(path));
        assign_graph(graph, *out_graph);
        const auto node_count = std::min(max_nodes, graph.nodes.size());
        out_graph->node_count = node_count;
        std::size_t parameter_offset = 0;
        for (std::size_t i = 0; i < node_count; ++i) {
            std::size_t node_param_count = 0;
            const auto remaining = parameter_offset < max_parameters ? (max_parameters - parameter_offset) : 0U;
            assign_preset(graph.nodes[i], out_nodes[i], out_parameters + parameter_offset, remaining, &node_param_count);
            out_node_parameter_counts[i] = node_param_count;
            parameter_offset += node_param_count;
        }
        *out_node_count = node_count;
        *out_parameter_count = parameter_offset;
        return SDR_DETECTOR_BRIDGE_OK;
    } catch (...) {
        if (out_node_count != nullptr) *out_node_count = 0;
        if (out_parameter_count != nullptr) *out_parameter_count = 0;
        return fail_code(SDR_DETECTOR_BRIDGE_ERROR_INTERNAL);
    }
}

} // extern C
