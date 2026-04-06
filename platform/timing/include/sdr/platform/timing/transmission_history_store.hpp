#pragma once

#include "sdr/platform/timing/historical_activity_model.hpp"

#include <string>

struct sqlite3;

namespace sdr::platform::timing {

class TransmissionHistoryStore {
public:
    explicit TransmissionHistoryStore(const std::string& database_path);
    ~TransmissionHistoryStore();

    TransmissionHistoryStore(const TransmissionHistoryStore&) = delete;
    TransmissionHistoryStore& operator=(const TransmissionHistoryStore&) = delete;

    [[nodiscard]] bool is_open() const noexcept;
    [[nodiscard]] std::string last_error() const;

    bool record_observation(const ActivityObservation& observation);
    [[nodiscard]] HistoricalActivityProfile build_profile(double frequency_hz,
                                                          int query_minute_of_day_utc,
                                                          int decay_half_life_minutes = 360) const;

private:
    bool initialize_schema();

    sqlite3* database_ {nullptr};
    std::string last_error_ {};
};

} // namespace sdr::platform::timing
