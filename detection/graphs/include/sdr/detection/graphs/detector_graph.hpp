#pragma once

#include "sdr/detection/presets/detector_preset.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::detection::graphs {

struct DetectorGraph {
    std::string name;
    std::vector<presets::DetectorPreset> nodes;

    [[nodiscard]] std::string serialize_text() const {
        std::ostringstream out;
        out << "graph.name=" << name << '\n';
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            const auto& node = nodes[i];
            out << "node." << i << ".name=" << node.name << '\n';
            out << "node." << i << ".detector_id=" << node.detector_id << '\n';
            out << "node." << i << ".enabled=" << (node.enabled ? "true" : "false") << '\n';
            for (const auto& [key, value] : node.parameters) {
                out << "node." << i << ".param." << key << "=" << value << '\n';
            }
        }
        return out.str();
    }

    static DetectorGraph parse_text(std::string_view text) {
        DetectorGraph graph;
        std::istringstream in{std::string(text)};
        std::string line;
        while (std::getline(in, line)) {
            const auto pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }
            const auto key = line.substr(0, pos);
            const auto value = line.substr(pos + 1);
            if (key == "graph.name") {
                graph.name = value;
                continue;
            }
            if (key.rfind("node.", 0) != 0) {
                continue;
            }
            const auto node_start = 5U;
            const auto dot_pos = key.find('.', node_start);
            if (dot_pos == std::string::npos) {
                continue;
            }
            std::size_t node_index = 0;
            try {
                node_index = static_cast<std::size_t>(std::stoull(key.substr(node_start, dot_pos - node_start)));
            } catch (...) {
                continue;
            }
            if (graph.nodes.size() <= node_index) {
                graph.nodes.resize(node_index + 1U);
            }
            auto& node = graph.nodes[node_index];
            const auto suffix = key.substr(dot_pos + 1);
            if (suffix == "name") {
                node.name = value;
            } else if (suffix == "detector_id") {
                node.detector_id = value;
            } else if (suffix == "enabled") {
                node.enabled = (value == "true");
            } else if (suffix.rfind("param.", 0) == 0) {
                node.parameters[suffix.substr(6)] = value;
            }
        }
        return graph;
    }
};

class DetectorGraphFileStore {
public:
    static void save(const std::filesystem::path& path, const DetectorGraph& graph) {
        std::ofstream out(path);
        if (!out.is_open()) throw std::runtime_error("failed to open detector graph for write");
        out << graph.serialize_text();
    }

    static DetectorGraph load(const std::filesystem::path& path) {
        std::ifstream in(path);
        if (!in.is_open()) throw std::runtime_error("failed to open detector graph for read");
        std::ostringstream buffer;
        buffer << in.rdbuf();
        return DetectorGraph::parse_text(buffer.str());
    }
};

} // namespace sdr::detection::graphs
