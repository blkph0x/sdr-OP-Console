#pragma once

#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sdr::detection::presets {

struct DetectorPreset {
    std::string name;
    std::string detector_id;
    bool enabled {true};
    std::map<std::string, std::string> parameters;

    [[nodiscard]] std::string serialize_text() const {
        std::ostringstream out;
        out << "name=" << name << '\n';
        out << "detector_id=" << detector_id << '\n';
        out << "enabled=" << (enabled ? "true" : "false") << '\n';
        for (const auto& [key, value] : parameters) {
            out << "param." << key << "=" << value << '\n';
        }
        return out.str();
    }

    static DetectorPreset parse_text(std::string_view text) {
        DetectorPreset preset;
        std::istringstream in{std::string(text)};
        std::string line;
        while (std::getline(in, line)) {
            const auto pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }
            auto key = line.substr(0, pos);
            auto value = line.substr(pos + 1);
            if (key == "name") {
                preset.name = value;
            } else if (key == "detector_id") {
                preset.detector_id = value;
            } else if (key == "enabled") {
                preset.enabled = (value == "true");
            } else if (key.rfind("param.", 0) == 0) {
                preset.parameters[key.substr(6)] = value;
            }
        }
        return preset;
    }
};

class DetectorPresetFileStore {
public:
    static void save(const std::filesystem::path& path, const DetectorPreset& preset) {
        std::ofstream out(path);
        if (!out.is_open()) throw std::runtime_error("failed to open detector preset for write");
        out << preset.serialize_text();
    }

    static DetectorPreset load(const std::filesystem::path& path) {
        std::ifstream in(path);
        if (!in.is_open()) throw std::runtime_error("failed to open detector preset for read");
        std::ostringstream buffer;
        buffer << in.rdbuf();
        return DetectorPreset::parse_text(buffer.str());
    }
};

} // namespace sdr::detection::presets
