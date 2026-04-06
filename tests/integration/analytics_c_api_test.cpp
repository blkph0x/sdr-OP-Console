#include "sdr/analytics/interop/c_api.hpp"

#include "sdr/analytics/db/sqlite_store.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_analytics_c_api_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"session-c", "rtl-001", "2026-04-01T01:00:00Z", 98.5e6, 2.4e6});
    store.insert_events("session-c", 2, {
        {.detector_id = "fixed_threshold", .absolute_frequency_hz = 98.55e6, .power_db = -27.0f, .threshold_db = -49.0f, .snr_db = 22.0f, .confidence = 0.95f},
    });

    SdrSessionSummaryC session_rows[8] {};
    session_rows[0].struct_size = sizeof(SdrSessionSummaryC);
    session_rows[0].abi_version = SDR_ANALYTICS_BRIDGE_ABI_VERSION;
    size_t session_count = 0;
    const auto rc_sessions = sdr_query_session_summaries(db_path.string().c_str(), session_rows, 8, &session_count);
    assert(rc_sessions == SDR_ANALYTICS_OK);
    assert(session_count == 1);
    assert(std::string(session_rows[0].session_id) == "session-c");
    assert(session_rows[0].abi_version == SDR_ANALYTICS_BRIDGE_ABI_VERSION);

    SdrDetectorTrendRowC trend_rows[8] {};
    trend_rows[0].struct_size = sizeof(SdrDetectorTrendRowC);
    trend_rows[0].abi_version = SDR_ANALYTICS_BRIDGE_ABI_VERSION;
    size_t trend_count = 0;
    const auto rc_trends = sdr_query_detector_trends(db_path.string().c_str(), trend_rows, 8, &trend_count);
    assert(rc_trends == SDR_ANALYTICS_OK);
    assert(trend_count == 1);
    assert(std::string(trend_rows[0].detector_id) == "fixed_threshold");

    SdrSessionSummaryC bad_summary{};
    bad_summary.struct_size = sizeof(SdrSessionSummaryC) - 1;
    bad_summary.abi_version = SDR_ANALYTICS_BRIDGE_ABI_VERSION;
    size_t bad_count = 0;
    const auto rc_bad = sdr_query_session_summaries(db_path.string().c_str(), &bad_summary, 1, &bad_count);
    assert(rc_bad == SDR_ANALYTICS_ERROR_ABI_MISMATCH);
    assert(std::string(sdr_analytics_last_error_message()) == "abi mismatch");

    const auto rc_null = sdr_query_detector_trends(nullptr, trend_rows, 8, &trend_count);
    assert(rc_null == SDR_ANALYTICS_ERROR_INVALID_ARGUMENT);
    assert(std::string(sdr_analytics_last_error_message()) == "invalid argument");

    std::cout << "analytics c api test passed\n";
    return 0;
}
