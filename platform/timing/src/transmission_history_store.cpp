#include "sdr/platform/timing/transmission_history_store.hpp"

#include <sqlite3.h>

#include <cmath>

namespace sdr::platform::timing {

TransmissionHistoryStore::TransmissionHistoryStore(const std::string& database_path) {
    if (sqlite3_open(database_path.c_str(), &database_) != SQLITE_OK) {
        last_error_ = sqlite3_errmsg(database_);
        sqlite3_close(database_);
        database_ = nullptr;
        return;
    }
    initialize_schema();
}

TransmissionHistoryStore::~TransmissionHistoryStore() {
    if (database_ != nullptr) {
        sqlite3_close(database_);
        database_ = nullptr;
    }
}

bool TransmissionHistoryStore::is_open() const noexcept {
    return database_ != nullptr;
}

std::string TransmissionHistoryStore::last_error() const {
    return last_error_;
}

bool TransmissionHistoryStore::initialize_schema() {
    static constexpr const char* kSchemaSql =
        "CREATE TABLE IF NOT EXISTS transmission_observations("
        "frequency_hz REAL NOT NULL,"
        "minute_of_day_utc INTEGER NOT NULL,"
        "dwell_seconds REAL NOT NULL,"
        "confidence REAL NOT NULL);"
        "CREATE INDEX IF NOT EXISTS idx_transmission_frequency ON transmission_observations(frequency_hz);";

    char* error_message = nullptr;
    if (sqlite3_exec(database_, kSchemaSql, nullptr, nullptr, &error_message) != SQLITE_OK) {
        last_error_ = error_message != nullptr ? error_message : "schema initialization failed";
        sqlite3_free(error_message);
        return false;
    }
    return true;
}

bool TransmissionHistoryStore::record_observation(const ActivityObservation& observation) {
    if (database_ == nullptr) {
        last_error_ = "database not open";
        return false;
    }

    sqlite3_stmt* statement = nullptr;
    static constexpr const char* kInsertSql =
        "INSERT INTO transmission_observations(frequency_hz, minute_of_day_utc, dwell_seconds, confidence) VALUES(?, ?, ?, ?);";

    if (sqlite3_prepare_v2(database_, kInsertSql, -1, &statement, nullptr) != SQLITE_OK) {
        last_error_ = sqlite3_errmsg(database_);
        return false;
    }

    sqlite3_bind_double(statement, 1, observation.frequency_hz);
    sqlite3_bind_int(statement, 2, observation.minute_of_day_utc);
    sqlite3_bind_double(statement, 3, observation.dwell_seconds);
    sqlite3_bind_double(statement, 4, observation.confidence);

    const int step_result = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (step_result != SQLITE_DONE) {
        last_error_ = sqlite3_errmsg(database_);
        return false;
    }
    return true;
}

HistoricalActivityProfile TransmissionHistoryStore::build_profile(double frequency_hz,
                                                                  int query_minute_of_day_utc,
                                                                  int decay_half_life_minutes) const {
    HistoricalActivityModel model;
    HistoricalActivityProfile profile {};
    profile.frequency_hz = frequency_hz;

    if (database_ == nullptr) {
        return profile;
    }

    sqlite3_stmt* statement = nullptr;
    static constexpr const char* kSelectSql =
        "SELECT frequency_hz, minute_of_day_utc, dwell_seconds, confidence FROM transmission_observations WHERE ABS(frequency_hz - ?) < 1.0;";

    if (sqlite3_prepare_v2(database_, kSelectSql, -1, &statement, nullptr) != SQLITE_OK) {
        return profile;
    }

    sqlite3_bind_double(statement, 1, frequency_hz);
    while (sqlite3_step(statement) == SQLITE_ROW) {
        model.add_observation(ActivityObservation {
            sqlite3_column_double(statement, 0),
            sqlite3_column_int(statement, 1),
            sqlite3_column_double(statement, 2),
            sqlite3_column_double(statement, 3)
        });
    }
    sqlite3_finalize(statement);
    return model.build_profile(frequency_hz, query_minute_of_day_utc, decay_half_life_minutes);
}

} // namespace sdr::platform::timing
