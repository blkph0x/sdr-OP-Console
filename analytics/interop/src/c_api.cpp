#include "sdr/analytics/interop/c_api.hpp"

#include "sdr/analytics/core/query_service.hpp"
#include "sdr/analytics/core/report_query_service.hpp"
#include "sdr/analytics/core/replay_session_service.hpp"
#include "sdr/analytics/core/session_timeline_service.hpp"
#include "sdr/analytics/core/trend_query_service.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"
#include "sdr/analytics/reports/session_bundle_exporter.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>

namespace {
constexpr unsigned int kAbiVersion = SDR_ANALYTICS_BRIDGE_ABI_VERSION;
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
        case SDR_ANALYTICS_OK: return "ok";
        case SDR_ANALYTICS_ERROR_INVALID_ARGUMENT: return "invalid argument";
        case SDR_ANALYTICS_ERROR_NOT_FOUND: return "not found";
        case SDR_ANALYTICS_ERROR_BUFFER_TOO_SMALL: return "buffer too small";
        case SDR_ANALYTICS_ERROR_ABI_MISMATCH: return "abi mismatch";
        case SDR_ANALYTICS_ERROR_IO: return "i/o failure";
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
    if (ptr == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
    if (ptr->struct_size != 0U && ptr->struct_size < sizeof(T)) return fail_code(SDR_ANALYTICS_ERROR_ABI_MISMATCH);
    if (ptr->abi_version != 0U && ptr->abi_version != kAbiVersion) return fail_code(SDR_ANALYTICS_ERROR_ABI_MISMATCH);
    return SDR_ANALYTICS_OK;
}

template <typename T>
int validate_output_array(T* ptr, std::size_t max_rows) {
    if (ptr == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
    if (max_rows == 0) return fail_code(SDR_ANALYTICS_ERROR_BUFFER_TOO_SMALL);
    return validate_output_struct(ptr);
}

int validate_out_count(size_t* out_count) {
    if (out_count == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
    return SDR_ANALYTICS_OK;
}

void copy_text(const std::string& source, char* destination, std::size_t capacity) {
    if (destination == nullptr || capacity == 0) return;
    const auto count = std::min(source.size(), capacity - 1);
    std::memcpy(destination, source.data(), count);
    destination[count] = '\0';
}

void assign_session_summary(const sdr::analytics::core::SessionSummary& source, SdrSessionSummaryC& destination) {
    stamp_header(destination.struct_size, destination.abi_version, sizeof(SdrSessionSummaryC));
    copy_text(source.session_id, destination.session_id, sizeof(destination.session_id));
    copy_text(source.device_id, destination.device_id, sizeof(destination.device_id));
    destination.event_count = source.event_count;
    destination.occupancy_bins = source.occupancy_bins;
    destination.min_frequency_hz = source.min_frequency_hz;
    destination.max_frequency_hz = source.max_frequency_hz;
}

void assign_detector_trend(const sdr::analytics::core::DetectorTrendRow& source, SdrDetectorTrendRowC& destination) {
    stamp_header(destination.struct_size, destination.abi_version, sizeof(SdrDetectorTrendRowC));
    copy_text(source.detector_id, destination.detector_id, sizeof(destination.detector_id));
    destination.event_count = source.event_count;
    destination.mean_frequency_hz = source.mean_frequency_hz;
    destination.mean_snr_db = source.mean_snr_db;
}

template <typename TOccupancy>
void assign_occupancy(const TOccupancy& source, SdrOccupancyRowC& destination) {
    stamp_header(destination.struct_size, destination.abi_version, sizeof(SdrOccupancyRowC));
    destination.bin_frequency_hz = source.bin_frequency_hz;
    destination.hit_count = source.hit_count;
    destination.mean_power_db = source.mean_power_db;
}

void assign_replay_detection(const sdr::analytics::core::SessionDetectionRow& source, SdrReplayDetectionRowC& destination) {
    stamp_header(destination.struct_size, destination.abi_version, sizeof(SdrReplayDetectionRowC));
    copy_text(source.detector_id, destination.detector_id, sizeof(destination.detector_id));
    destination.frame_index = source.frame_index;
    destination.frequency_hz = source.frequency_hz;
    destination.power_db = source.power_db;
    destination.threshold_db = source.threshold_db;
    destination.snr_db = source.snr_db;
    destination.confidence = source.confidence;
}

void assign_timeline_row(const sdr::analytics::core::SessionTimelineRow& source, SdrSessionTimelineRowC& destination) {
    stamp_header(destination.struct_size, destination.abi_version, sizeof(SdrSessionTimelineRowC));
    destination.frame_index = source.frame_index;
    copy_text(source.detector_id, destination.detector_id, sizeof(destination.detector_id));
    destination.frequency_hz = source.frequency_hz;
    destination.power_db = source.power_db;
    destination.threshold_db = source.threshold_db;
    destination.snr_db = source.snr_db;
    destination.confidence = source.confidence;
}
}

extern "C" {

const char* sdr_analytics_last_error_message(void) {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    return g_last_error_message.empty() ? "ok" : g_last_error_message.c_str();
}

int sdr_query_session_summaries(const char* sqlite_path, SdrSessionSummaryC* out_rows, size_t max_rows, size_t* out_count) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_out_count(out_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_rows, max_rows); rc != SDR_ANALYTICS_OK) return rc;
        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        sdr::analytics::core::QueryService service(store);
        const auto rows = service.list_session_summaries();
        const auto count = std::min(max_rows, rows.size());
        for (size_t i = 0; i < count; ++i) assign_session_summary(rows[i], out_rows[i]);
        *out_count = count;
        return SDR_ANALYTICS_OK;
    } catch (...) {
        if (out_count != nullptr) *out_count = 0;
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

int sdr_query_detector_trends(const char* sqlite_path, SdrDetectorTrendRowC* out_rows, size_t max_rows, size_t* out_count) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_out_count(out_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_rows, max_rows); rc != SDR_ANALYTICS_OK) return rc;
        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        sdr::analytics::core::TrendQueryService service(store);
        const auto rows = service.detector_counts();
        const auto count = std::min(max_rows, rows.size());
        for (size_t i = 0; i < count; ++i) assign_detector_trend(rows[i], out_rows[i]);
        *out_count = count;
        return SDR_ANALYTICS_OK;
    } catch (...) {
        if (out_count != nullptr) *out_count = 0;
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

int sdr_query_top_occupancy(const char* sqlite_path, SdrOccupancyRowC* out_rows, size_t max_rows, size_t* out_count) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_out_count(out_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_rows, max_rows); rc != SDR_ANALYTICS_OK) return rc;
        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        sdr::analytics::core::ReportQueryService service(store);
        const auto snapshot = service.build_dashboard(max_rows);
        const auto count = std::min(max_rows, snapshot.top_occupancy.size());
        for (size_t i = 0; i < count; ++i) assign_occupancy(snapshot.top_occupancy[i], out_rows[i]);
        *out_count = count;
        return SDR_ANALYTICS_OK;
    } catch (...) {
        if (out_count != nullptr) *out_count = 0;
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

int sdr_load_replay_workspace(const char* sqlite_path,
                              const char* session_id,
                              SdrSessionSummaryC* out_session,
                              SdrReplayDetectionRowC* out_detections,
                              size_t max_detections,
                              size_t* out_detection_count,
                              SdrOccupancyRowC* out_occupancy,
                              size_t max_occupancy,
                              size_t* out_occupancy_count) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr || session_id == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_output_struct(out_session); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_out_count(out_detection_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_out_count(out_occupancy_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_detections, max_detections); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_occupancy, max_occupancy); rc != SDR_ANALYTICS_OK) return rc;

        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        sdr::analytics::core::ReplaySessionService service(store);
        const auto workspace = service.load_workspace(session_id);
        assign_session_summary(workspace.session, *out_session);

        const auto detection_count = std::min(max_detections, workspace.detections.size());
        for (size_t i = 0; i < detection_count; ++i) assign_replay_detection(workspace.detections[i], out_detections[i]);
        *out_detection_count = detection_count;

        const auto occupancy_count = std::min(max_occupancy, workspace.occupancy.size());
        for (size_t i = 0; i < occupancy_count; ++i) assign_occupancy(workspace.occupancy[i], out_occupancy[i]);
        *out_occupancy_count = occupancy_count;
        return SDR_ANALYTICS_OK;
    } catch (...) {
        if (out_detection_count != nullptr) *out_detection_count = 0;
        if (out_occupancy_count != nullptr) *out_occupancy_count = 0;
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

int sdr_query_session_timeline(const char* sqlite_path,
                               const char* session_id,
                               SdrSessionTimelineRowC* out_rows,
                               size_t max_rows,
                               size_t* out_count) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr || session_id == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        if (const auto rc = validate_out_count(out_count); rc != SDR_ANALYTICS_OK) return rc;
        if (const auto rc = validate_output_array(out_rows, max_rows); rc != SDR_ANALYTICS_OK) return rc;
        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        sdr::analytics::core::SessionTimelineService service(store);
        const auto rows = service.list_timeline(session_id, max_rows);
        const auto count = std::min(max_rows, rows.size());
        for (size_t i = 0; i < count; ++i) assign_timeline_row(rows[i], out_rows[i]);
        *out_count = count;
        return SDR_ANALYTICS_OK;
    } catch (...) {
        if (out_count != nullptr) *out_count = 0;
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

int sdr_export_session_bundle(const char* sqlite_path,
                              const char* session_id,
                              const char* output_dir,
                              const char* annotations_path) {
    clear_last_error();
    try {
        if (sqlite_path == nullptr || session_id == nullptr || output_dir == nullptr) return fail_code(SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
        sdr::analytics::db::SqliteSessionStore store{std::filesystem::path(sqlite_path)};
        const std::filesystem::path annotations = annotations_path != nullptr ? std::filesystem::path(annotations_path) : std::filesystem::path{};
        (void)sdr::analytics::reports::SessionBundleExporter::export_bundle(store, session_id, std::filesystem::path(output_dir), annotations);
        return SDR_ANALYTICS_OK;
    } catch (...) {
        return fail_code(SDR_ANALYTICS_ERROR_INTERNAL);
    }
}

} // extern C
