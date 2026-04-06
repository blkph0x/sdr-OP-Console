#include "sdr/analytics/core/event_analytics.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"
#include "sdr/analytics/reports/report_exporter.hpp"
#include "sdr/devices/core/device_registry.hpp"
#include "sdr/devices/fake/fake_radio_device.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"
#include "sdr/detection/burst/burst_detector.hpp"
#include "sdr/detection/ca_cfar/ca_cfar_detector.hpp"
#include "sdr/detection/core/detector_runtime.hpp"
#include "sdr/detection/fixed_threshold/fixed_threshold_detector.hpp"
#include "sdr/detection/os_cfar/os_cfar_detector.hpp"
#include "sdr/detection/postprocess/event_postprocessor.hpp"
#include "sdr/detection/presets/detector_preset.hpp"
#include "sdr/detection/transient/transient_detector.hpp"
#include "sdr/dsp/spectrum/overlap_psd_processor.hpp"
#include "sdr/platform/config/app_config.hpp"
#include "sdr/platform/logging/logger.hpp"
#include "sdr/platform/runtime/service_lifecycle.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/recording/core/iq_recording_writer.hpp"
#include "sdr/recording/core/segmented_iq_recording_writer.hpp"
#include "sdr/recording/replay/threshold_trace_exporter.hpp"
#include "sdr/analytics/core/query_service.hpp"
#include "sdr/analytics/core/report_query_service.hpp"
#include "sdr/devices/rtl/rtl_dynamic_backend.hpp"
#include "sdr/devices/soapy/soapy_dynamic_backend.hpp"
#include "sdr/plugins/host/plugin_host.hpp"
#include "sdr/plugins/samples/peak_marker_plugin.hpp"
#include "sdr/recording/replay/iq_replay_runner.hpp"
#include "sdr/recording/triggers/triggered_recorder.hpp"
#include "sdr/scanning/core/scan_scheduler.hpp"
#include "sdr/streaming/core/stream_service.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace runtime = sdr::platform::runtime;
namespace logging = sdr::platform::logging;
namespace config = sdr::platform::config;
namespace telemetry = sdr::platform::telemetry;
namespace devices = sdr::devices::core;
namespace streaming = sdr::streaming::core;
namespace spectrum = sdr::dsp::spectrum;
namespace detection = sdr::detection::core;
namespace fs = std::filesystem;

class BootstrapService final : public runtime::IService {
public:
    explicit BootstrapService(telemetry::TelemetryBus& telemetry_bus)
        : telemetry_bus_(telemetry_bus) {}

    std::string name() const override { return "bootstrap-service"; }

    void initialize() override {
        state_ = runtime::ServiceState::initialized;
        logging::Logger::instance().log(logging::LogLevel::info, name(), "initialized");
        telemetry_bus_.publish("service.initialized", name(), "bootstrap service initialized");
    }

    void start() override {
        state_ = runtime::ServiceState::running;
        logging::Logger::instance().log(logging::LogLevel::info, name(), "started");
        telemetry_bus_.publish("service.started", name(), "bootstrap service started");
    }

    void stop() noexcept override {
        state_ = runtime::ServiceState::stopped;
        logging::Logger::instance().log(logging::LogLevel::info, name(), "stopped");
        telemetry_bus_.publish("service.stopped", name(), "bootstrap service stopped");
    }

    runtime::ServiceState state() const noexcept override { return state_; }

private:
    telemetry::TelemetryBus& telemetry_bus_;
    runtime::ServiceState state_ {runtime::ServiceState::created};
};

int main() {
    telemetry::TelemetryBus telemetry_bus;
    config::ConfigService config_service;

    runtime::ServiceLifecycleManager lifecycle;
    lifecycle.register_service(std::make_shared<BootstrapService>(telemetry_bus));
    lifecycle.initialize_all();
    lifecycle.start_all();

    devices::DeviceDiscoveryService discovery;
    discovery.add_device({.id = "fake-001", .backend = "fake", .model = "Synthetic SDR", .serial = "SIM0001"});
    discovery.add_device({.id = "rtl-001", .backend = "rtl", .model = "RTL-SDR v4", .serial = "RTL0001"});
    discovery.add_device({.id = "hackrf-001", .backend = "hackrf", .model = "HackRF One", .serial = "HRF0001"});
    discovery.add_device({.id = "airspy-001", .backend = "airspy", .model = "Airspy R2", .serial = "AIR0001"});
    discovery.add_device({.id = "soapy-001", .backend = "soapy", .model = "Generic Soapy Device", .serial = "SOAPY001"});

    devices::DeviceRegistry registry;
    registry.register_factory("fake", sdr::devices::fake::make_fake_radio_device);
    registry.register_factory("rtl", sdr::devices::stub::make_rtl_radio_device);
    registry.register_factory("hackrf", sdr::devices::stub::make_hackrf_radio_device);
    registry.register_factory("airspy", sdr::devices::stub::make_airspy_radio_device);
    registry.register_factory("soapy", sdr::devices::stub::make_soapy_radio_device);

    const auto discovered = discovery.enumerate_backend(config_service.current().default_backend);
    if (discovered.empty()) {
        std::cerr << "No devices found for backend: " << config_service.current().default_backend << '\n';
        lifecycle.stop_all();
        return 1;
    }

    streaming::StreamService stream_service(registry, telemetry_bus);
    auto session = stream_service.create_session(
        discovered.front(),
        streaming::StreamSessionConfig {
            .backend_name = config_service.current().default_backend,
            .center_frequency_hz = config_service.current().default_center_frequency_hz,
            .sample_rate_sps = config_service.current().default_sample_rate_sps,
            .bandwidth_hz = config_service.current().default_bandwidth_hz,
            .read_batch_size = 4096,
        });

    session->start();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    const std::string session_id = "app-session-001";
    const auto output_dir = fs::temp_directory_path() / "sdr_app_capture";
    fs::remove_all(output_dir);

    sdr::recording::core::IqRecordingWriter writer(output_dir, {
        .session_id = session_id,
        .device_id = discovered.front().id,
        .center_frequency_hz = config_service.current().default_center_frequency_hz,
        .sample_rate_sps = config_service.current().default_sample_rate_sps,
        .iq_file_name = "capture.iqf32"
    });
    sdr::recording::triggers::TriggeredRecorder triggered_recorder(writer, {.pre_trigger_packets = 2, .post_trigger_packets = 2});
    sdr::recording::core::SegmentedIqRecordingWriter segmented_writer(output_dir / "segments", {
        .session_id = session_id,
        .device_id = discovered.front().id,
        .center_frequency_hz = config_service.current().default_center_frequency_hz,
        .sample_rate_sps = config_service.current().default_sample_rate_sps,
        .iq_file_name = "capture_0.iqf32"
    }, 2);

    spectrum::OverlapPsdProcessor psd_processor({.fft_size = 1024, .hop_size = 512, .average_count = 2});
    sdr::detection::presets::DetectorPreset preset;
    preset.name = "Default Wideband";
    preset.detector_id = "detector-chain";
    preset.parameters["fixed_threshold_db"] = "-55";
    preset.parameters["ca_cfar_threshold_offset_db"] = "8";
    preset.parameters["os_cfar_threshold_offset_db"] = "7";

    sdr::detection::core::DetectorRuntime detector_runtime(&telemetry_bus);
    detector_runtime.add_detector(std::make_unique<sdr::detection::fixed_threshold::FixedThresholdDetector>());
    detector_runtime.add_detector(std::make_unique<sdr::detection::ca_cfar::CaCfarDetector>());
    detector_runtime.add_detector(std::make_unique<sdr::detection::os_cfar::OsCfarDetector>());
    detector_runtime.add_detector(std::make_unique<sdr::detection::burst::BurstDetector>());
    detector_runtime.add_detector(std::make_unique<sdr::detection::transient::TransientDetector>());

    sdr::detection::postprocess::EventPostprocessor postprocessor;
    sdr::scanning::core::ScanScheduler scheduler;
    scheduler.add_range({99.5e6, 100.5e6, 250e3, 2});

    sdr::plugins::host::PluginHost plugin_host(&telemetry_bus);
    const auto plugin_load = plugin_host.register_detector_plugin(std::make_shared<sdr::plugins::samples::PeakMarkerPlugin>());
    if (plugin_load.loaded) {
        detector_runtime.add_detector(plugin_host.create_detector(plugin_load.plugin_id));
    }

    std::vector<streaming::StreamPacket> captured_packets;
    std::vector<sdr::detection::core::DetectionEvent> all_events;
    std::vector<sdr::dsp::spectrum::SpectrumFrame> frames;
    std::size_t suppressed_events = 0;
    std::uint64_t frame_index = 1;

    for (int cycle = 0; cycle < 4; ++cycle) {
        const auto scan_target = scheduler.next();
        session->retune(scan_target.center_frequency_hz);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));

        auto packet = session->read_packet();
        if (packet.metadata.sample_count == 0U) {
            continue;
        }
        triggered_recorder.push_packet(packet);
        captured_packets.push_back(packet);
        segmented_writer.append_packet(packet);

        auto next_frames = psd_processor.process(
            packet.samples.span().subspan(0, packet.metadata.sample_count),
            scan_target.center_frequency_hz,
            config_service.current().default_sample_rate_sps);
        for (const auto& frame : next_frames) {
            auto result = detector_runtime.process(frame, {
                .frame_index = frame_index,
                .center_frequency_hz = frame.center_frequency_hz,
                .sample_rate_sps = frame.sample_rate_sps,
            });
            sdr::recording::replay::ThresholdTraceExporter::export_csv(output_dir / "threshold_traces.csv", result, frame_index);
            auto processed = postprocessor.process(result.events, frame_index);
            suppressed_events += processed.suppressed_events;
            triggered_recorder.on_events(processed.accepted_events);
            scheduler.note_activity(processed.accepted_events);
            all_events.insert(all_events.end(), processed.accepted_events.begin(), processed.accepted_events.end());
            frames.push_back(frame);
            ++frame_index;
        }
    }
    triggered_recorder.finalize();
    segmented_writer.finalize();

    if (captured_packets.empty() || frames.empty()) {
        std::cerr << "No capture packets or frames produced\n";
        session->stop();
        lifecycle.stop_all();
        return 1;
    }

    sdr::detection::core::DetectorRuntime replay_runtime;
    replay_runtime.add_detector(std::make_unique<sdr::detection::fixed_threshold::FixedThresholdDetector>());
    replay_runtime.add_detector(std::make_unique<sdr::detection::ca_cfar::CaCfarDetector>());
    replay_runtime.add_detector(std::make_unique<sdr::detection::burst::BurstDetector>());
    sdr::recording::replay::IqReplayRunner replay_runner(
        {.chunk_samples = 1024, .center_frequency_hz = config_service.current().default_center_frequency_hz, .sample_rate_sps = config_service.current().default_sample_rate_sps},
        {.fft_size = 1024, .hop_size = 512, .average_count = 2},
        replay_runtime);
    const auto replay_summary = replay_runner.run_file(output_dir / "capture.iqf32");

    const auto snapshot = session->snapshot();
    const auto occupancy = sdr::analytics::core::EventAnalytics::build_occupancy(all_events, 25'000.0);

    const auto db_path = output_dir / "session.db";
    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({session_id, discovered.front().id, "2026-04-01T00:00:00Z", config_service.current().default_center_frequency_hz, config_service.current().default_sample_rate_sps});
    store.insert_events(session_id, 1, all_events);
    store.replace_occupancy(session_id, occupancy);
    sdr::analytics::core::QueryService query_service(store);
    const auto session_summaries = query_service.list_session_summaries();
    sdr::analytics::core::ReportQueryService report_query_service(store);
    const auto dashboard = report_query_service.build_dashboard();

    sdr::devices::rtl::RtlBackend rtl_probe;
    const auto rtl_available = rtl_probe.available();
    sdr::devices::soapy::SoapyBackend soapy_probe;
    const auto soapy_available = soapy_probe.probe();

    sdr::analytics::reports::SessionReportModel report_model;
    report_model.session_id = session_id;
    report_model.device_id = discovered.front().id;
    report_model.packet_count = snapshot.packet_count;
    report_model.dropped_samples = snapshot.dropped_samples_total;
    report_model.replay_frames = replay_summary.frames_processed;
    report_model.replay_events = replay_summary.events_detected;
    report_model.events = all_events;
    report_model.occupancy = occupancy;

    const auto csv_report = sdr::analytics::reports::ReportExporter::to_csv(report_model);
    const auto json_report = sdr::analytics::reports::ReportExporter::to_json(report_model);
    const auto text_report = sdr::analytics::reports::ReportExporter::to_text_summary(report_model);

    std::ofstream(output_dir / "report.csv", std::ios::out | std::ios::trunc) << csv_report;
    std::ofstream(output_dir / "report.json", std::ios::out | std::ios::trunc) << json_report;
    std::ofstream(output_dir / "report.txt", std::ios::out | std::ios::trunc) << text_report;

    telemetry_bus.publish("stream.read", discovered.front().id, "read packet from stream session");

    std::cout << "Registered backends: ";
    for (const auto& backend : registry.backends()) {
        std::cout << backend << ' ';
    }
    std::cout << '\n';
    std::cout << "Opened device: " << discovered.front().id << " (" << discovered.front().model << ")\n";
    std::cout << "Captured packets: " << captured_packets.size() << '\n';
    std::cout << "Dropped samples total: " << snapshot.dropped_samples_total << '\n';
    std::cout << "Session restarts: " << snapshot.restart_count << '\n';
    std::cout << "Last peak frequency: " << std::llround(frames.back().bin_frequency_hz(frames.back().peak_bin)) << " Hz\n";
    std::cout << "Accepted detections: " << all_events.size() << '\n';
    std::cout << "Suppressed detections: " << suppressed_events << '\n';
    std::cout << "Occupancy bins: " << occupancy.size() << '\n';
    std::cout << "Replay frames processed: " << replay_summary.frames_processed << '\n';
    std::cout << "Replay detections: " << replay_summary.events_detected << '\n';
    std::cout << "Loaded plugin: " << (plugin_load.loaded ? plugin_load.plugin_id : std::string("none")) << "\n";
    std::cout << "Session summaries: " << session_summaries.size() << "\n";
    std::cout << "Dashboard trends / occupancy rows: " << dashboard.detector_trends.size() << "/" << dashboard.top_occupancy.size() << "\n";
    std::cout << "RTL probe available: " << (rtl_available ? "yes" : "no") << "\n";
    std::cout << "Soapy probe available: " << (soapy_available ? "yes" : "no") << "\n";
    std::cout << "Segment count: " << segmented_writer.index().size() << "\n";
    std::cout << "SQLite sessions/events/occupancy rows: "
              << store.count_rows("sessions") << '/'
              << store.count_rows("events") << '/'
              << store.count_rows("occupancy_bins") << '\n';
    std::cout << "Recording output: " << writer.iq_path().string() << '\n';
    std::cout << "Report output: " << (output_dir / "report.json").string() << '\n';
    std::cout << "Preset bytes: " << preset.serialize_text().size() << '\n';
    std::cout << "Telemetry events: " << telemetry_bus.size() << '\n';

    session->stop();
    lifecycle.stop_all();
    return 0;
}
