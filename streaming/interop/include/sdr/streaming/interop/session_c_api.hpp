#pragma once
#include <cstddef>
#include <cstdint>
#ifdef _WIN32
  #ifdef SDR_SESSION_BRIDGE_EXPORTS
    #define SDR_SESSION_API __declspec(dllexport)
  #else
    #define SDR_SESSION_API __declspec(dllimport)
  #endif
#else
  #define SDR_SESSION_API
#endif
static constexpr uint32_t SDR_SESSION_BRIDGE_ABI_VERSION = 1;
enum { SDR_SESSION_OK=0, SDR_SESSION_ERROR_INVALID_ARGUMENT=-1, SDR_SESSION_ERROR_NOT_FOUND=-2, SDR_SESSION_ERROR_INVALID_STATE=-3, SDR_SESSION_ERROR_ABI_MISMATCH=-4 };
struct SdrSessionSnapshotC { uint32_t struct_size{}, abi_version{}; uint32_t state{}; uint64_t total_samples_read{}, packet_count{}, dropped_samples_total{}, restart_count{}; };
struct SdrSessionPacketInfoC { uint32_t struct_size{}, abi_version{}; size_t sample_count{}; uint64_t first_sample_timestamp{}, last_sample_timestamp{}, packet_sequence{}, dropped_samples{}; uint32_t overflowed{}; };
struct SdrScanTargetC { double center_frequency_hz{}; uint32_t dwell_frames{}; };
struct SdrSpectrumSnapshotC { uint32_t struct_size{}, abi_version{}; size_t bin_count{}; double center_frequency_hz{}, sample_rate_sps{}; };
struct SdrWaterfallSnapshotC { uint32_t struct_size{}, abi_version{}; size_t row_count{}, column_count{}; };
struct SdrLiveDetectionSummaryC { uint32_t struct_size{}, abi_version{}; size_t event_count{}, trace_count{}; };
struct SdrLiveDetectionEventC { double absolute_frequency_hz{}; int bin_index{}; float power_db{}, threshold_db{}, snr_db{}, confidence{}; };
struct SdrMarkerOverlayC { double frequency_hz{}; char label[64]{}; };
struct SdrHistoricalDetectionEventC { SdrLiveDetectionEventC event{}; uint64_t frame_index{}; };
struct SdrAnnotationC { uint64_t annotation_id{}; char title[64]{}; char note[128]{}; double frequency_hz{}; int bin_index{}; float power_db{}; uint64_t frame_index{}; };
struct SdrActiveDetectorGraphC { uint32_t struct_size{}, abi_version{}; char name[64]{}; size_t node_count{}; };
struct SdrActiveDetectorPresetC { char name[64]{}; char detector_id[64]{}; uint32_t enabled{}; size_t parameter_count{}; };
struct SdrLiveIdentificationC { uint32_t struct_size{}, abi_version{}; char label[64]{}; float confidence{}; };
struct SdrViewerRouteC { char title[64]{}; char artifact_type[32]{}; };
struct SdrDecoderArtifactSummaryC { char decoder_id[64]{}; char artifact_type[32]{}; char artifact_name[64]{}; char payload_preview[128]{}; uint32_t decode_success{}; };
struct SdrTrunkingSystemSummaryC { uint32_t struct_size{}, abi_version{}; uint32_t protocol_kind{}; char system_id[64]{}; char site_id[64]{}; };
struct SdrTrunkingGrantEventC { uint32_t talkgroup_id{}; uint32_t source_id{}; double assigned_frequency_hz{}; };
struct SdrTrunkingFollowStatusC { uint32_t struct_size{}, abi_version{}; uint32_t valid{}; double target_frequency_hz{}; char reason[64]{}; };
extern "C" {
SDR_SESSION_API const char* sdr_session_last_error_message();
SDR_SESSION_API int sdr_session_probe_rtl(); SDR_SESSION_API int sdr_session_probe_soapy(); SDR_SESSION_API int sdr_session_probe_airspy(); SDR_SESSION_API int sdr_session_probe_hackrf(); SDR_SESSION_API int sdr_session_probe_sdrplay(); SDR_SESSION_API int sdr_session_probe_lime(); SDR_SESSION_API int sdr_session_probe_bladerf(); SDR_SESSION_API int sdr_session_probe_uhd(); SDR_SESSION_API int sdr_session_probe_pluto();
SDR_SESSION_API int sdr_session_create_fake(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_rtl(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_soapy(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_airspy(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_hackrf(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_sdrplay(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_lime(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_bladerf(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_uhd(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_create_pluto(const char*,double,double,double,size_t,unsigned long long*);
SDR_SESSION_API int sdr_session_start(unsigned long long); SDR_SESSION_API int sdr_session_stop(unsigned long long); SDR_SESSION_API int sdr_session_destroy(unsigned long long); SDR_SESSION_API int sdr_session_retune(unsigned long long,double); SDR_SESSION_API int sdr_session_configure_audio(unsigned long long,const char*,uint32_t,uint32_t); SDR_SESSION_API int sdr_session_read_packet(unsigned long long,SdrSessionPacketInfoC*); SDR_SESSION_API int sdr_session_get_snapshot(unsigned long long,SdrSessionSnapshotC*); SDR_SESSION_API int sdr_session_clear_scan_plan(unsigned long long);
SDR_SESSION_API int sdr_session_add_scan_range(unsigned long long,double,double,double,uint32_t); SDR_SESSION_API int sdr_session_step_scan(unsigned long long,SdrScanTargetC*);
SDR_SESSION_API int sdr_session_get_latest_spectrum(unsigned long long,float*,size_t,SdrSpectrumSnapshotC*); SDR_SESSION_API int sdr_session_get_waterfall(unsigned long long,float*,size_t,size_t,SdrWaterfallSnapshotC*);
SDR_SESSION_API int sdr_session_apply_detector_preset_file(unsigned long long,const char*); SDR_SESSION_API int sdr_session_get_active_detector_preset(unsigned long long,SdrActiveDetectorPresetC*); SDR_SESSION_API int sdr_session_apply_detector_graph_file(unsigned long long,const char*); SDR_SESSION_API int sdr_session_get_active_detector_graph(unsigned long long,SdrActiveDetectorGraphC*); SDR_SESSION_API int sdr_session_get_latest_detection_summary(unsigned long long,SdrLiveDetectionSummaryC*); SDR_SESSION_API int sdr_session_get_latest_detection_events(unsigned long long,SdrLiveDetectionEventC*,size_t,size_t*); SDR_SESSION_API int sdr_session_get_latest_marker_overlays(unsigned long long,SdrMarkerOverlayC*,size_t,size_t*); SDR_SESSION_API int sdr_session_get_latest_threshold_trace(unsigned long long,float*,size_t,size_t*);
SDR_SESSION_API int sdr_session_get_event_history(unsigned long long,SdrHistoricalDetectionEventC*,size_t,size_t*); SDR_SESSION_API int sdr_session_add_annotation(unsigned long long,const char*,const char*,double,int,float,uint64_t); SDR_SESSION_API int sdr_session_get_annotations(unsigned long long,SdrAnnotationC*,size_t,size_t*); SDR_SESSION_API int sdr_session_save_annotations(unsigned long long,const char*); SDR_SESSION_API int sdr_session_load_annotations(unsigned long long,const char*);
SDR_SESSION_API int sdr_session_get_latest_identification(unsigned long long,SdrLiveIdentificationC*); SDR_SESSION_API int sdr_session_get_latest_viewer_routes(unsigned long long,SdrViewerRouteC*,size_t,size_t*); SDR_SESSION_API int sdr_session_get_latest_decoder_artifacts(unsigned long long,SdrDecoderArtifactSummaryC*,size_t,size_t*);
SDR_SESSION_API int sdr_session_get_latest_trunking_system(unsigned long long,SdrTrunkingSystemSummaryC*); SDR_SESSION_API int sdr_session_get_latest_trunking_grants(unsigned long long,SdrTrunkingGrantEventC*,size_t,size_t*); SDR_SESSION_API int sdr_session_get_trunking_follow_status(unsigned long long,SdrTrunkingFollowStatusC*);
}
