#pragma once

#include <stddef.h>

#ifdef _WIN32
  #ifdef SDR_ANALYTICS_BRIDGE_EXPORTS
    #define SDR_ANALYTICS_BRIDGE_API __declspec(dllexport)
  #else
    #define SDR_ANALYTICS_BRIDGE_API __declspec(dllimport)
  #endif
#else
  #define SDR_ANALYTICS_BRIDGE_API
#endif

#define SDR_ANALYTICS_BRIDGE_ABI_VERSION 1u

typedef enum SdrAnalyticsErrorCode {
    SDR_ANALYTICS_OK = 0,
    SDR_ANALYTICS_ERROR_INVALID_ARGUMENT = -1,
    SDR_ANALYTICS_ERROR_NOT_FOUND = -2,
    SDR_ANALYTICS_ERROR_BUFFER_TOO_SMALL = -3,
    SDR_ANALYTICS_ERROR_ABI_MISMATCH = -4,
    SDR_ANALYTICS_ERROR_IO = -5,
    SDR_ANALYTICS_ERROR_INTERNAL = -6
} SdrAnalyticsErrorCode;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SdrSessionSummaryC {
    unsigned int struct_size;
    unsigned int abi_version;
    char session_id[64];
    char device_id[64];
    size_t event_count;
    size_t occupancy_bins;
    double min_frequency_hz;
    double max_frequency_hz;
} SdrSessionSummaryC;

typedef struct SdrDetectorTrendRowC {
    unsigned int struct_size;
    unsigned int abi_version;
    char detector_id[64];
    size_t event_count;
    double mean_frequency_hz;
    double mean_snr_db;
} SdrDetectorTrendRowC;

typedef struct SdrOccupancyRowC {
    unsigned int struct_size;
    unsigned int abi_version;
    double bin_frequency_hz;
    size_t hit_count;
    double mean_power_db;
} SdrOccupancyRowC;

typedef struct SdrReplayDetectionRowC {
    unsigned int struct_size;
    unsigned int abi_version;
    char detector_id[64];
    unsigned long long frame_index;
    double frequency_hz;
    double power_db;
    double threshold_db;
    double snr_db;
    double confidence;
} SdrReplayDetectionRowC;

typedef struct SdrSessionTimelineRowC {
    unsigned int struct_size;
    unsigned int abi_version;
    unsigned long long frame_index;
    char detector_id[64];
    double frequency_hz;
    double power_db;
    double threshold_db;
    double snr_db;
    double confidence;
} SdrSessionTimelineRowC;

SDR_ANALYTICS_BRIDGE_API const char* sdr_analytics_last_error_message(void);

SDR_ANALYTICS_BRIDGE_API int sdr_query_session_summaries(const char* sqlite_path, SdrSessionSummaryC* out_rows, size_t max_rows, size_t* out_count);
SDR_ANALYTICS_BRIDGE_API int sdr_query_detector_trends(const char* sqlite_path, SdrDetectorTrendRowC* out_rows, size_t max_rows, size_t* out_count);
SDR_ANALYTICS_BRIDGE_API int sdr_query_top_occupancy(const char* sqlite_path, SdrOccupancyRowC* out_rows, size_t max_rows, size_t* out_count);
SDR_ANALYTICS_BRIDGE_API int sdr_load_replay_workspace(const char* sqlite_path,
                                                       const char* session_id,
                                                       SdrSessionSummaryC* out_session,
                                                       SdrReplayDetectionRowC* out_detections,
                                                       size_t max_detections,
                                                       size_t* out_detection_count,
                                                       SdrOccupancyRowC* out_occupancy,
                                                       size_t max_occupancy,
                                                       size_t* out_occupancy_count);
SDR_ANALYTICS_BRIDGE_API int sdr_query_session_timeline(const char* sqlite_path,
                                                        const char* session_id,
                                                        SdrSessionTimelineRowC* out_rows,
                                                        size_t max_rows,
                                                        size_t* out_count);
SDR_ANALYTICS_BRIDGE_API int sdr_export_session_bundle(const char* sqlite_path,
                                                     const char* session_id,
                                                     const char* output_dir,
                                                     const char* annotations_path);

#ifdef __cplusplus
}
#endif
