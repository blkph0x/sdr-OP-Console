#pragma once

#include <stddef.h>

#ifdef _WIN32
  #ifdef SDR_DETECTOR_BRIDGE_EXPORTS
    #define SDR_DETECTOR_BRIDGE_API __declspec(dllexport)
  #else
    #define SDR_DETECTOR_BRIDGE_API __declspec(dllimport)
  #endif
#else
  #define SDR_DETECTOR_BRIDGE_API
#endif

#define SDR_DETECTOR_BRIDGE_ABI_VERSION 1u

typedef enum SdrDetectorBridgeErrorCode {
    SDR_DETECTOR_BRIDGE_OK = 0,
    SDR_DETECTOR_BRIDGE_ERROR_INVALID_ARGUMENT = -1,
    SDR_DETECTOR_BRIDGE_ERROR_BUFFER_TOO_SMALL = -2,
    SDR_DETECTOR_BRIDGE_ERROR_ABI_MISMATCH = -3,
    SDR_DETECTOR_BRIDGE_ERROR_IO = -4,
    SDR_DETECTOR_BRIDGE_ERROR_INTERNAL = -5
} SdrDetectorBridgeErrorCode;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SdrDetectorParameterC {
    unsigned int struct_size;
    unsigned int abi_version;
    char key[64];
    char value[64];
} SdrDetectorParameterC;

typedef struct SdrDetectorGraphC {
    unsigned int struct_size;
    unsigned int abi_version;
    char name[64];
    size_t node_count;
} SdrDetectorGraphC;

typedef struct SdrDetectorPresetC {
    unsigned int struct_size;
    unsigned int abi_version;
    char name[64];
    char detector_id[64];
    int enabled;
    size_t parameter_count;
} SdrDetectorPresetC;

SDR_DETECTOR_BRIDGE_API const char* sdr_detector_bridge_last_error_message(void);

SDR_DETECTOR_BRIDGE_API int sdr_detector_preset_save(const char* path,
                                                     const SdrDetectorPresetC* preset,
                                                     const SdrDetectorParameterC* parameters,
                                                     size_t parameter_count);
SDR_DETECTOR_BRIDGE_API int sdr_detector_preset_load(const char* path,
                                                     SdrDetectorPresetC* out_preset,
                                                     SdrDetectorParameterC* out_parameters,
                                                     size_t max_parameters,
                                                     size_t* out_parameter_count);
SDR_DETECTOR_BRIDGE_API int sdr_detector_graph_save(const char* path,
                                                    const SdrDetectorGraphC* graph,
                                                    const SdrDetectorPresetC* nodes,
                                                    const SdrDetectorParameterC* parameters,
                                                    const size_t* node_parameter_counts,
                                                    size_t node_count,
                                                    size_t parameter_count);
SDR_DETECTOR_BRIDGE_API int sdr_detector_graph_load(const char* path,
                                                    SdrDetectorGraphC* out_graph,
                                                    SdrDetectorPresetC* out_nodes,
                                                    size_t max_nodes,
                                                    SdrDetectorParameterC* out_parameters,
                                                    size_t max_parameters,
                                                    size_t* out_node_count,
                                                    size_t* out_parameter_count,
                                                    size_t* out_node_parameter_counts);

#ifdef __cplusplus
}
#endif
