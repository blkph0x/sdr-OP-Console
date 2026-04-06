#include "sdr/analytics/reports/report_exporter.hpp"

#include <iostream>
#include <string>
#include <vector>

int main() {
    sdr::analytics::reports::SessionReportModel model;
    model.session_id = "sess-001";
    model.device_id = "fake-001";
    model.packet_count = 3;
    model.dropped_samples = 0;
    model.replay_frames = 4;
    model.replay_events = 2;
    model.events.push_back({"fixed_threshold", 1, 100.1e6, -10.0f, -20.0f, 10.0f, 0.9f});
    model.occupancy.push_back({100.1e6, 2, -11.0f});
    model.timeline.push_back({1, "fixed_threshold", 100.1e6, -10.0f, 0.9f});
    model.annotations.push_back({1, "Emitter", "Confirmed narrowband carrier", 100.1e6, -10.0f});

    const auto csv = sdr::analytics::reports::ReportExporter::to_csv(model);
    const auto json = sdr::analytics::reports::ReportExporter::to_json(model);
    const auto text = sdr::analytics::reports::ReportExporter::to_text_summary(model);
    const auto markdown = sdr::analytics::reports::ReportExporter::to_markdown(model);
    if (csv.find("fixed_threshold") == std::string::npos || json.find("\"session_id\": \"sess-001\"") == std::string::npos || text.find("Top occupancy bin") == std::string::npos || markdown.find("# SDR Session Report") == std::string::npos) {
        std::cerr << "report exporter output invalid\n";
        return 1;
    }
    return 0;
}
