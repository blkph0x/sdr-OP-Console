#pragma once
#include "sdr/scanning/core/scan_scheduler.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace sdr::scanning::core {
struct ScanProfile { std::string profile_name; std::vector<ScanRange> ranges; };
class ScanProfileSerializer {
public:
    static std::string serialize(const ScanProfile& profile) {
        std::ostringstream out; out << "profile_name=" << profile.profile_name << '\n';
        for (const auto& range : profile.ranges) out << "range=" << range.start_hz << ',' << range.stop_hz << ',' << range.step_hz << ',' << range.dwell_frames << '\n';
        return out.str();
    }
    static ScanProfile parse(const std::string& text) {
        std::istringstream in(text); std::string line; ScanProfile profile;
        while (std::getline(in, line)) {
            if (line.rfind("profile_name=", 0) == 0) { profile.profile_name = line.substr(13); continue; }
            if (line.rfind("range=", 0) == 0) {
                std::stringstream ss(line.substr(6)); std::string item; std::vector<std::string> values; while (std::getline(ss, item, ',')) values.push_back(item);
                if (values.size() != 4U) throw std::runtime_error("invalid range entry");
                profile.ranges.push_back({std::stod(values[0]), std::stod(values[1]), std::stod(values[2]), static_cast<std::size_t>(std::stoull(values[3]))});
            }
        }
        return profile;
    }
    static void save_file(const std::filesystem::path& path, const ScanProfile& profile) { std::ofstream out(path); if (!out.is_open()) throw std::runtime_error("failed to open scan profile for write"); out << serialize(profile); }
    static ScanProfile load_file(const std::filesystem::path& path) { std::ifstream in(path); if (!in.is_open()) throw std::runtime_error("failed to open scan profile for read"); std::ostringstream buffer; buffer << in.rdbuf(); return parse(buffer.str()); }
};
} // namespace sdr::scanning::core
