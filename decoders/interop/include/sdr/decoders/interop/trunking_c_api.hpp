#pragma once

#include <cstddef>
#include <cstdint>

#ifdef _WIN32
  #ifdef SDR_DECODERS_BRIDGE_EXPORTS
    #define SDR_DECODERS_EXPORT __declspec(dllexport)
  #else
    #define SDR_DECODERS_EXPORT __declspec(dllimport)
  #endif
#else
  #define SDR_DECODERS_EXPORT
#endif

extern "C" {

static constexpr std::uint32_t SDR_TRUNKING_BRIDGE_ABI_VERSION = 1;

enum SdrTrunkingBridgeErrorCode {
    SDR_TRUNKING_BRIDGE_OK = 0,
    SDR_TRUNKING_BRIDGE_INVALID_ARGUMENT = 1,
    SDR_TRUNKING_BRIDGE_ABI_MISMATCH = 2,
};

struct SdrStructHeaderC {
    std::uint32_t struct_size;
    std::uint32_t abi_version;
};

struct SdrTrunkingSystemSummaryC {
    SdrStructHeaderC header;
    char protocol[32];
    char system_label[128];
    char site_label[128];
    char detail[256];
};

struct SdrTrunkingActivityRowC {
    SdrStructHeaderC header;
    char protocol[32];
    char talkgroup[32];
    char source_unit[32];
    char channel[32];
    std::uint32_t event_count;
    char last_event_kind[64];
};

struct SdrRadioActivityRowC {
    SdrStructHeaderC header;
    char protocol[32];
    char radio_id[32];
    char last_talkgroup[32];
    char last_channel[32];
    std::uint32_t event_count;
    char last_event_kind[64];
};

struct SdrTrunkingFollowTransitionC {
    SdrStructHeaderC header;
    char protocol[32];
    char from_target[64];
    char to_target[64];
    char frequency_mhz[32];
    char reason[64];
};

SDR_DECODERS_EXPORT const char* sdr_trunking_bridge_last_error_message();

SDR_DECODERS_EXPORT int sdr_trunking_copy_system_summary(
    const SdrTrunkingSystemSummaryC* out_summary,
    std::size_t summary_capacity,
    std::size_t* out_count);

SDR_DECODERS_EXPORT int sdr_trunking_copy_activity_rows(
    const SdrTrunkingActivityRowC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count);

SDR_DECODERS_EXPORT int sdr_trunking_copy_radio_activity_rows(
    const SdrRadioActivityRowC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count);

SDR_DECODERS_EXPORT int sdr_trunking_copy_follow_transitions(
    const SdrTrunkingFollowTransitionC* out_rows,
    std::size_t row_capacity,
    std::size_t* out_count);

SDR_DECODERS_EXPORT int sdr_trunking_build_demo_snapshot();

}
