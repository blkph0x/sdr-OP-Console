#pragma once

#include "sdr/analytics/db/schema.hpp"
#include "sdr/analytics/core/event_analytics.hpp"
#include "sdr/detection/core/detector_types.hpp"

#include <sqlite3.h>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::analytics::db {

struct SessionRecord {
    std::string id;
    std::string device_id;
    std::string started_utc;
    double center_frequency_hz {0.0};
    double sample_rate_sps {0.0};
};

class SqliteSessionStore {
public:
    explicit SqliteSessionStore(const std::filesystem::path& path) {
        if (sqlite3_open(path.string().c_str(), &db_) != SQLITE_OK) {
            throw std::runtime_error("failed to open sqlite database");
        }
        execute_batch(Schema::sqlite_ddl());
        execute("PRAGMA user_version = " + std::to_string(Schema::sqlite_user_version()) + ";");
    }

    ~SqliteSessionStore() {
        if (db_ != nullptr) {
            sqlite3_close(db_);
            db_ = nullptr;
        }
    }

    SqliteSessionStore(const SqliteSessionStore&) = delete;
    SqliteSessionStore& operator=(const SqliteSessionStore&) = delete;

    void execute_batch(const std::vector<std::string>& statements) {
        for (const auto& statement : statements) {
            execute(statement);
        }
    }

    void execute(std::string_view statement) {
        char* error_message = nullptr;
        if (sqlite3_exec(db_, std::string(statement).c_str(), nullptr, nullptr, &error_message) != SQLITE_OK) {
            std::string message = error_message != nullptr ? error_message : "sqlite exec failed";
            sqlite3_free(error_message);
            throw std::runtime_error(message);
        }
    }

    void insert_session(const SessionRecord& record) {
        constexpr const char* sql =
            "INSERT OR REPLACE INTO sessions(id, device_id, started_utc, center_frequency_hz, sample_rate_sps) VALUES(?, ?, ?, ?, ?);";
        sqlite3_stmt* statement = nullptr;
        prepare(sql, &statement);
        bind_text(statement, 1, record.id);
        bind_text(statement, 2, record.device_id);
        bind_text(statement, 3, record.started_utc);
        sqlite3_bind_double(statement, 4, record.center_frequency_hz);
        sqlite3_bind_double(statement, 5, record.sample_rate_sps);
        step_done(statement);
        sqlite3_finalize(statement);
    }

    void insert_events(std::string_view session_id, std::uint64_t frame_index, const std::vector<sdr::detection::core::DetectionEvent>& events) {
        constexpr const char* sql =
            "INSERT INTO events(session_id, detector_id, frame_index, frequency_hz, power_db, threshold_db, snr_db, confidence) VALUES(?, ?, ?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* statement = nullptr;
        prepare(sql, &statement);
        for (const auto& event : events) {
            sqlite3_reset(statement);
            sqlite3_clear_bindings(statement);
            bind_text(statement, 1, std::string(session_id));
            bind_text(statement, 2, event.detector_id);
            sqlite3_bind_int64(statement, 3, static_cast<sqlite3_int64>(frame_index));
            sqlite3_bind_double(statement, 4, event.absolute_frequency_hz);
            sqlite3_bind_double(statement, 5, event.power_db);
            sqlite3_bind_double(statement, 6, event.threshold_db);
            sqlite3_bind_double(statement, 7, event.snr_db);
            sqlite3_bind_double(statement, 8, event.confidence);
            step_done(statement);
        }
        sqlite3_finalize(statement);
    }

    void replace_occupancy(std::string_view session_id, const std::vector<sdr::analytics::core::OccupancyBinSummary>& bins) {
        constexpr const char* delete_sql = "DELETE FROM occupancy_bins WHERE session_id = ?;";
        sqlite3_stmt* delete_stmt = nullptr;
        prepare(delete_sql, &delete_stmt);
        bind_text(delete_stmt, 1, std::string(session_id));
        step_done(delete_stmt);
        sqlite3_finalize(delete_stmt);

        constexpr const char* insert_sql =
            "INSERT INTO occupancy_bins(session_id, bin_hz, hit_count, mean_power_db) VALUES(?, ?, ?, ?);";
        sqlite3_stmt* statement = nullptr;
        prepare(insert_sql, &statement);
        for (const auto& bin : bins) {
            sqlite3_reset(statement);
            sqlite3_clear_bindings(statement);
            bind_text(statement, 1, std::string(session_id));
            sqlite3_bind_double(statement, 2, bin.bin_frequency_hz);
            sqlite3_bind_int64(statement, 3, static_cast<sqlite3_int64>(bin.hit_count));
            sqlite3_bind_double(statement, 4, bin.mean_power_db);
            step_done(statement);
        }
        sqlite3_finalize(statement);
    }

    [[nodiscard]] std::size_t count_rows(std::string_view table_name) const {
        sqlite3_stmt* statement = nullptr;
        const std::string sql = "SELECT COUNT(*) FROM " + std::string(table_name) + ";";
        prepare(sql.c_str(), &statement);
        const auto rc = sqlite3_step(statement);
        if (rc != SQLITE_ROW) {
            sqlite3_finalize(statement);
            throw std::runtime_error("failed to count rows");
        }
        const auto count = static_cast<std::size_t>(sqlite3_column_int64(statement, 0));
        sqlite3_finalize(statement);
        return count;
    }

    [[nodiscard]] std::vector<std::string> session_ids() const {
        sqlite3_stmt* statement = nullptr;
        prepare("SELECT id FROM sessions ORDER BY id;", &statement);
        std::vector<std::string> ids;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
            ids.emplace_back(text != nullptr ? text : "");
        }
        sqlite3_finalize(statement);
        return ids;
    }

public:
    [[nodiscard]] int user_version() const {
        sqlite3_stmt* statement = nullptr;
        prepare("PRAGMA user_version;", &statement);
        const auto rc = sqlite3_step(statement);
        if (rc != SQLITE_ROW) {
            sqlite3_finalize(statement);
            throw std::runtime_error("failed to query sqlite user_version");
        }
        const auto version = sqlite3_column_int(statement, 0);
        sqlite3_finalize(statement);
        return version;
    }

    [[nodiscard]] sqlite3* raw() const noexcept { return db_; }

private:
    void prepare(const char* sql, sqlite3_stmt** statement) const {
        if (sqlite3_prepare_v2(db_, sql, -1, statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
    }

    static void bind_text(sqlite3_stmt* statement, int index, const std::string& value) {
        if (sqlite3_bind_text(statement, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
            throw std::runtime_error("failed to bind sqlite text");
        }
    }

    void step_done(sqlite3_stmt* statement) const {
        if (sqlite3_step(statement) != SQLITE_DONE) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
    }

    sqlite3* db_ {nullptr};
};

} // namespace sdr::analytics::db
