cmake_minimum_required(VERSION 3.20)
project(SdrPlatform VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(SDR_BUILD_TESTS "Build tests" ON)

find_package(SQLite3 REQUIRED)

add_library(sdr_platform_runtime
    platform/runtime/src/service_lifecycle.cpp
)
target_include_directories(sdr_platform_runtime PUBLIC platform/runtime/include)

add_library(sdr_platform_logging
    platform/logging/src/logger.cpp
)
target_include_directories(sdr_platform_logging PUBLIC platform/logging/include)
target_link_libraries(sdr_platform_logging PUBLIC sdr_platform_runtime)

add_library(sdr_platform_config
    platform/config/src/app_config.cpp
)
target_include_directories(sdr_platform_config PUBLIC platform/config/include)

add_library(sdr_platform_telemetry
    platform/telemetry/src/telemetry_bus.cpp
)
target_include_directories(sdr_platform_telemetry PUBLIC platform/telemetry/include)

add_library(sdr_platform_support INTERFACE)
target_include_directories(sdr_platform_support INTERFACE platform/support/include)
target_link_libraries(sdr_platform_support INTERFACE sdr_platform_config sdr_platform_telemetry sdr_streaming_core)

add_library(sdr_platform_intelligence
    platform/intelligence/src/signal_classifier.cpp
    platform/intelligence/src/decoder_registry.cpp
    platform/intelligence/src/decoder_arbitrator.cpp
    platform/intelligence/src/auto_lock_policy.cpp
    platform/intelligence/src/external_decoder_bridge.cpp
    platform/intelligence/src/decoder_plugin_host.cpp
)
target_include_directories(sdr_platform_intelligence PUBLIC platform/intelligence/include)
target_link_libraries(sdr_platform_intelligence PUBLIC sdr_platform_runtime)

add_library(sdr_platform_timing
    platform/timing/src/smart_scan_scheduler.cpp
    platform/timing/src/geo_timing_service.cpp
    platform/timing/src/satellite_pass_service.cpp
    platform/timing/src/transmission_window_database.cpp
    platform/timing/src/historical_activity_model.cpp
    platform/timing/src/transmission_history_store.cpp
)
target_include_directories(sdr_platform_timing PUBLIC platform/timing/include)
target_link_libraries(sdr_platform_timing PUBLIC sdr_platform_runtime SQLite::SQLite3)

add_library(sdr_platform_audio
    platform/audio/src/voice_routing_service.cpp
)
target_include_directories(sdr_platform_audio PUBLIC platform/audio/include)
target_link_libraries(sdr_platform_audio PUBLIC sdr_platform_runtime)

add_library(sdr_platform_weather
    platform/weather/src/weather_image_pipeline.cpp
)
target_include_directories(sdr_platform_weather PUBLIC platform/weather/include)
target_link_libraries(sdr_platform_weather PUBLIC sdr_platform_runtime)


add_library(sdr_platform_analysis
    platform/analysis/src/unknown_signal_workbench.cpp
)
target_include_directories(sdr_platform_analysis PUBLIC platform/analysis/include)
target_link_libraries(sdr_platform_analysis PUBLIC sdr_platform_runtime)

add_library(sdr_platform_integration
    platform/integration/src/intelligent_signal_pipeline.cpp
)
target_include_directories(sdr_platform_integration PUBLIC platform/integration/include)
target_link_libraries(sdr_platform_integration PUBLIC sdr_platform_intelligence sdr_platform_audio sdr_platform_runtime)

add_library(sdr_platform_operations
    platform/operations/src/operations_orchestrator.cpp
)
target_include_directories(sdr_platform_operations PUBLIC platform/operations/include)
target_link_libraries(sdr_platform_operations PUBLIC sdr_platform_integration sdr_platform_timing sdr_platform_analysis sdr_platform_weather sdr_platform_audio sdr_platform_runtime)

add_library(sdr_devices_core
    devices/core/src/device_registry.cpp
)
target_include_directories(sdr_devices_core PUBLIC devices/core/include)

add_library(sdr_dsp_core INTERFACE)
target_include_directories(sdr_dsp_core INTERFACE dsp/core/include)

add_library(sdr_dsp_buffers INTERFACE)
target_include_directories(sdr_dsp_buffers INTERFACE dsp/buffers/include)

add_library(sdr_dsp_convert INTERFACE)
target_include_directories(sdr_dsp_convert INTERFACE dsp/convert/include)

add_library(sdr_dsp_window INTERFACE)
target_include_directories(sdr_dsp_window INTERFACE dsp/window/include)

add_library(sdr_dsp_fft INTERFACE)
target_include_directories(sdr_dsp_fft INTERFACE dsp/fft/include)


add_library(sdr_dsp_statistics INTERFACE)
target_include_directories(sdr_dsp_statistics INTERFACE dsp/statistics/include)

add_library(sdr_dsp_spectrum INTERFACE)
target_include_directories(sdr_dsp_spectrum INTERFACE dsp/spectrum/include)
target_link_libraries(sdr_dsp_spectrum INTERFACE sdr_dsp_fft sdr_dsp_window sdr_dsp_statistics)

add_library(sdr_detection_core INTERFACE)
target_include_directories(sdr_detection_core INTERFACE detection/core/include)
target_link_libraries(sdr_detection_core INTERFACE sdr_dsp_spectrum sdr_platform_telemetry)

add_library(sdr_detection_fixed_threshold INTERFACE)
target_include_directories(sdr_detection_fixed_threshold INTERFACE detection/fixed_threshold/include)
target_link_libraries(sdr_detection_fixed_threshold INTERFACE sdr_detection_core)

add_library(sdr_detection_ca_cfar INTERFACE)
target_include_directories(sdr_detection_ca_cfar INTERFACE detection/ca_cfar/include)
target_link_libraries(sdr_detection_ca_cfar INTERFACE sdr_detection_core)


add_library(sdr_detection_os_cfar INTERFACE)
target_include_directories(sdr_detection_os_cfar INTERFACE detection/os_cfar/include)
target_link_libraries(sdr_detection_os_cfar INTERFACE sdr_detection_core)

add_library(sdr_detection_postprocess INTERFACE)
target_include_directories(sdr_detection_postprocess INTERFACE detection/postprocess/include)
target_link_libraries(sdr_detection_postprocess INTERFACE sdr_detection_core)

add_library(sdr_detection_presets INTERFACE)
target_include_directories(sdr_detection_presets INTERFACE detection/presets/include)

add_library(sdr_detection_graphs INTERFACE)
target_include_directories(sdr_detection_graphs INTERFACE detection/graphs/include)
target_link_libraries(sdr_detection_graphs INTERFACE sdr_detection_presets)

add_library(sdr_detection_interop
    ${CMAKE_CURRENT_SOURCE_DIR}/detection/interop/src/preset_c_api.cpp
)
target_compile_definitions(sdr_detection_interop PRIVATE SDR_DETECTOR_BRIDGE_EXPORTS)
target_include_directories(sdr_detection_interop PUBLIC detection/interop/include)
target_link_libraries(sdr_detection_interop PUBLIC sdr_detection_presets sdr_detection_graphs)

add_library(sdr_detector_bridge SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/detection/interop/src/preset_c_api.cpp
)
target_compile_definitions(sdr_detector_bridge PRIVATE SDR_DETECTOR_BRIDGE_EXPORTS)
target_include_directories(sdr_detector_bridge PUBLIC detection/interop/include)
target_link_libraries(sdr_detector_bridge PUBLIC sdr_detection_presets sdr_detection_graphs)
set_target_properties(sdr_detector_bridge PROPERTIES PREFIX "" OUTPUT_NAME "sdr_detector_bridge")


add_library(sdr_devices_stub INTERFACE)
target_include_directories(sdr_devices_stub INTERFACE devices/stub/include)

add_library(sdr_devices_rtl INTERFACE)
target_include_directories(sdr_devices_rtl INTERFACE devices/rtl/include)
target_link_libraries(sdr_devices_rtl INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_soapy INTERFACE)
target_include_directories(sdr_devices_soapy INTERFACE devices/soapy/include)
target_link_libraries(sdr_devices_soapy INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_airspy INTERFACE)
target_include_directories(sdr_devices_airspy INTERFACE devices/airspy/include)
target_link_libraries(sdr_devices_airspy INTERFACE sdr_devices_core)

add_library(sdr_devices_hackrf INTERFACE)
target_include_directories(sdr_devices_hackrf INTERFACE devices/hackrf/include)
target_link_libraries(sdr_devices_hackrf INTERFACE sdr_devices_core)

add_library(sdr_devices_sdrplay INTERFACE)
target_include_directories(sdr_devices_sdrplay INTERFACE devices/sdrplay/include)
target_link_libraries(sdr_devices_sdrplay INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_lime INTERFACE)
target_include_directories(sdr_devices_lime INTERFACE devices/lime/include)
target_link_libraries(sdr_devices_lime INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_bladerf INTERFACE)
target_include_directories(sdr_devices_bladerf INTERFACE devices/bladerf/include)
target_link_libraries(sdr_devices_bladerf INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_uhd INTERFACE)
target_include_directories(sdr_devices_uhd INTERFACE devices/uhd/include)
target_link_libraries(sdr_devices_uhd INTERFACE sdr_devices_core sdr_devices_stub)

add_library(sdr_devices_pluto INTERFACE)
target_include_directories(sdr_devices_pluto INTERFACE devices/pluto/include)
target_link_libraries(sdr_devices_pluto INTERFACE sdr_devices_core sdr_devices_stub)


add_library(sdr_detection_burst INTERFACE)
target_include_directories(sdr_detection_burst INTERFACE detection/burst/include)
target_link_libraries(sdr_detection_burst INTERFACE sdr_detection_core)

add_library(sdr_detection_transient INTERFACE)
target_include_directories(sdr_detection_transient INTERFACE detection/transient/include)
target_link_libraries(sdr_detection_transient INTERFACE sdr_detection_core)

add_library(sdr_devices_fake
    devices/fake/src/fake_radio_device.cpp
)
target_include_directories(sdr_devices_fake PUBLIC devices/fake/include)
target_link_libraries(sdr_devices_fake PUBLIC sdr_devices_core sdr_dsp_buffers)

add_library(sdr_streaming_core
    streaming/core/src/stream_service.cpp
    streaming/core/src/stream_session.cpp
)
target_include_directories(sdr_streaming_core PUBLIC streaming/core/include)
target_link_libraries(sdr_streaming_core PUBLIC sdr_devices_core sdr_dsp_core sdr_platform_telemetry)


add_library(sdr_streaming_interop
    streaming/interop/src/session_c_api.cpp
)
target_compile_definitions(sdr_streaming_interop PRIVATE SDR_SESSION_BRIDGE_EXPORTS)
target_include_directories(sdr_streaming_interop PUBLIC streaming/interop/include dsp/spectrum/include dsp/fft/include dsp/window/include dsp/statistics/include scanning/core/include detection/core/include)
target_link_libraries(sdr_streaming_interop PUBLIC sdr_streaming_core sdr_devices_fake sdr_devices_soapy sdr_devices_rtl sdr_devices_airspy sdr_devices_hackrf sdr_devices_sdrplay sdr_devices_lime sdr_devices_bladerf sdr_devices_uhd sdr_devices_pluto sdr_platform_telemetry sdr_detection_fixed_threshold sdr_detection_ca_cfar sdr_detection_os_cfar sdr_detection_presets sdr_detection_graphs)

add_library(sdr_session_bridge SHARED
    streaming/interop/src/session_c_api.cpp
)
target_compile_definitions(sdr_session_bridge PRIVATE SDR_SESSION_BRIDGE_EXPORTS)
target_include_directories(sdr_session_bridge PUBLIC streaming/interop/include dsp/spectrum/include dsp/fft/include dsp/window/include dsp/statistics/include scanning/core/include detection/core/include)
target_link_libraries(sdr_session_bridge PUBLIC sdr_streaming_core sdr_devices_fake sdr_devices_soapy sdr_devices_rtl sdr_devices_airspy sdr_devices_hackrf sdr_devices_sdrplay sdr_devices_lime sdr_devices_bladerf sdr_devices_uhd sdr_devices_pluto sdr_platform_telemetry sdr_detection_fixed_threshold sdr_detection_ca_cfar sdr_detection_os_cfar sdr_detection_presets sdr_detection_graphs)
set_target_properties(sdr_session_bridge PROPERTIES PREFIX "" OUTPUT_NAME "sdr_session_bridge")

add_library(sdr_streaming_ingest INTERFACE)
target_include_directories(sdr_streaming_ingest INTERFACE streaming/ingest/include)
target_link_libraries(sdr_streaming_ingest INTERFACE sdr_dsp_buffers sdr_dsp_convert sdr_streaming_core sdr_platform_telemetry)


add_library(sdr_recording_core INTERFACE)
target_include_directories(sdr_recording_core INTERFACE recording/core/include)
target_link_libraries(sdr_recording_core INTERFACE sdr_streaming_core)

add_library(sdr_recording_replay INTERFACE)
target_include_directories(sdr_recording_replay INTERFACE recording/replay/include)
target_link_libraries(sdr_recording_replay INTERFACE sdr_recording_core sdr_dsp_spectrum sdr_detection_core)


add_library(sdr_recording_triggers INTERFACE)
target_include_directories(sdr_recording_triggers INTERFACE recording/triggers/include)
target_link_libraries(sdr_recording_triggers INTERFACE sdr_recording_core sdr_detection_core)

add_library(sdr_analytics_db INTERFACE)
target_include_directories(sdr_analytics_db INTERFACE analytics/db/include)
target_link_libraries(sdr_analytics_db INTERFACE SQLite::SQLite3)

add_library(sdr_analytics_core INTERFACE)
target_include_directories(sdr_analytics_core INTERFACE analytics/core/include)
target_link_libraries(sdr_analytics_core INTERFACE sdr_analytics_db sdr_detection_core)



add_library(sdr_analytics_reports INTERFACE)
target_include_directories(sdr_analytics_reports INTERFACE analytics/reports/include)
target_link_libraries(sdr_analytics_reports INTERFACE sdr_analytics_core)

add_library(sdr_analytics_interop
    analytics/interop/src/c_api.cpp
)
target_include_directories(sdr_analytics_interop PUBLIC analytics/interop/include)
target_link_libraries(sdr_analytics_interop PUBLIC sdr_analytics_core sdr_analytics_reports SQLite::SQLite3)

add_library(sdr_analytics_bridge SHARED
    analytics/interop/src/c_api.cpp
)
target_compile_definitions(sdr_analytics_bridge PRIVATE SDR_ANALYTICS_BRIDGE_EXPORTS)
target_include_directories(sdr_analytics_bridge PUBLIC analytics/interop/include)
target_link_libraries(sdr_analytics_bridge PUBLIC sdr_analytics_core sdr_analytics_reports SQLite::SQLite3)
set_target_properties(sdr_analytics_bridge PROPERTIES PREFIX "" OUTPUT_NAME "sdr_analytics_bridge")

add_library(sdr_scanning_core INTERFACE)
target_include_directories(sdr_scanning_core INTERFACE scanning/core/include)
target_link_libraries(sdr_scanning_core INTERFACE sdr_detection_core)

add_library(sdr_plugins_sdk INTERFACE)
target_include_directories(sdr_plugins_sdk INTERFACE plugins/sdk/include)
target_link_libraries(sdr_plugins_sdk INTERFACE sdr_detection_core)

add_library(sdr_plugins_shared INTERFACE)
target_include_directories(sdr_plugins_shared INTERFACE plugins/shared/include)
target_link_libraries(sdr_plugins_shared INTERFACE sdr_plugins_sdk)
if(UNIX AND NOT APPLE)
    target_link_libraries(sdr_plugins_shared INTERFACE dl)

    add_executable(sdr_detector_graph_c_api_test tests/integration/detector_graph_c_api_test.cpp)
    target_link_libraries(sdr_detector_graph_c_api_test PRIVATE sdr_detection_interop)
    add_test(NAME sdr_detector_graph_c_api_test COMMAND sdr_detector_graph_c_api_test)

    add_executable(sdr_session_detector_graph_c_api_test tests/integration/session_detector_graph_c_api_test.cpp)
    target_link_libraries(sdr_session_detector_graph_c_api_test PRIVATE sdr_streaming_interop sdr_detection_interop)
    add_test(NAME sdr_session_detector_graph_c_api_test COMMAND sdr_session_detector_graph_c_api_test)

    add_executable(sdr_session_live_events_c_api_test tests/integration/session_live_events_c_api_test.cpp)
    target_link_libraries(sdr_session_live_events_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_session_live_events_c_api_test COMMAND sdr_session_live_events_c_api_test)

    add_executable(sdr_session_event_history_annotation_c_api_test tests/integration/session_event_history_annotation_c_api_test.cpp)
    target_link_libraries(sdr_session_event_history_annotation_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_session_event_history_annotation_c_api_test COMMAND sdr_session_event_history_annotation_c_api_test)
endif()

add_library(sdr_plugins_host INTERFACE)
target_include_directories(sdr_plugins_host INTERFACE plugins/host/include)
target_link_libraries(sdr_plugins_host INTERFACE sdr_plugins_sdk sdr_plugins_shared sdr_platform_telemetry)

add_library(sdr_plugins_samples INTERFACE)
target_include_directories(sdr_plugins_samples INTERFACE plugins/samples/include)
target_link_libraries(sdr_plugins_samples INTERFACE sdr_plugins_sdk sdr_detection_core sdr_dsp_spectrum)

add_library(sdr_peak_marker_plugin SHARED
    plugins/samples/src/peak_marker_plugin_export.cpp
)
target_include_directories(sdr_peak_marker_plugin PRIVATE plugins/samples/include)
target_link_libraries(sdr_peak_marker_plugin PRIVATE sdr_plugins_samples)
set_target_properties(sdr_peak_marker_plugin PROPERTIES PREFIX "" OUTPUT_NAME "peak_marker_plugin")


add_executable(sdr_sdrplay_lime_probe_test tests/integration/sdrplay_lime_probe_test.cpp)
target_link_libraries(sdr_sdrplay_lime_probe_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_sdrplay_lime_probe_test COMMAND sdr_sdrplay_lime_probe_test)

add_executable(sdr_sdrplay_lime_session_c_api_test tests/integration/sdrplay_lime_session_c_api_test.cpp)
target_link_libraries(sdr_sdrplay_lime_session_c_api_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_sdrplay_lime_session_c_api_test COMMAND sdr_sdrplay_lime_session_c_api_test)

add_executable(sdr_bladerf_uhd_pluto_probe_test tests/integration/bladerf_uhd_pluto_probe_test.cpp)
target_link_libraries(sdr_bladerf_uhd_pluto_probe_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_bladerf_uhd_pluto_probe_test COMMAND sdr_bladerf_uhd_pluto_probe_test)

add_executable(sdr_bladerf_uhd_pluto_session_c_api_test tests/integration/bladerf_uhd_pluto_session_c_api_test.cpp)
target_link_libraries(sdr_bladerf_uhd_pluto_session_c_api_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_bladerf_uhd_pluto_session_c_api_test COMMAND sdr_bladerf_uhd_pluto_session_c_api_test)

add_executable(sdr_backend_api_normalization_test tests/integration/backend_api_normalization_test.cpp)
target_link_libraries(sdr_backend_api_normalization_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_backend_api_normalization_test COMMAND sdr_backend_api_normalization_test)

add_executable(sdr_app
    app/src/main.cpp
)
target_link_libraries(sdr_app
    PRIVATE
        sdr_platform_runtime
        sdr_platform_logging
        sdr_platform_config
        sdr_platform_telemetry
        sdr_devices_core
        sdr_devices_stub
        sdr_devices_fake
        sdr_devices_rtl
        sdr_devices_soapy
        sdr_dsp_core
        sdr_dsp_buffers
        sdr_dsp_convert
        sdr_dsp_window
        sdr_dsp_fft
        sdr_dsp_statistics
        sdr_dsp_spectrum
        sdr_detection_core
        sdr_detection_fixed_threshold
        sdr_detection_ca_cfar
        sdr_detection_os_cfar
        sdr_detection_postprocess
        sdr_detection_presets
        sdr_detection_burst
        sdr_detection_transient
        sdr_streaming_core
        sdr_streaming_ingest
        sdr_streaming_interop
        sdr_recording_core
        sdr_recording_replay
        sdr_recording_triggers
        sdr_analytics_db
        sdr_analytics_core
        sdr_analytics_reports
        sdr_analytics_interop
        sdr_scanning_core
        sdr_plugins_sdk
        sdr_plugins_shared
        sdr_plugins_host
        sdr_plugins_samples
)

if(SDR_BUILD_TESTS)
    add_executable(sdr_operations_orchestrator_test tests/integration/operations_orchestrator_test.cpp)
    target_link_libraries(sdr_operations_orchestrator_test PRIVATE sdr_platform_operations)
    enable_testing()


    add_executable(sdr_smoke_test tests/smoke/smoke_test.cpp)
    target_link_libraries(sdr_smoke_test PRIVATE sdr_platform_runtime)
    add_test(NAME sdr_smoke_test COMMAND sdr_smoke_test)

    add_executable(sdr_device_registry_test tests/integration/device_registry_test.cpp)
    target_link_libraries(sdr_device_registry_test PRIVATE sdr_devices_core sdr_devices_fake)
    add_test(NAME sdr_device_registry_test COMMAND sdr_device_registry_test)

    add_executable(sdr_fake_stream_test tests/integration/fake_stream_test.cpp)
    target_link_libraries(sdr_fake_stream_test PRIVATE sdr_devices_fake)
    add_test(NAME sdr_fake_stream_test COMMAND sdr_fake_stream_test)

    add_executable(sdr_ring_buffer_test tests/integration/ring_buffer_test.cpp)
    target_link_libraries(sdr_ring_buffer_test PRIVATE sdr_dsp_buffers)
    add_test(NAME sdr_ring_buffer_test COMMAND sdr_ring_buffer_test)

    add_executable(sdr_config_telemetry_test tests/integration/config_telemetry_test.cpp)
    target_link_libraries(sdr_config_telemetry_test PRIVATE sdr_platform_config sdr_platform_telemetry)
    add_test(NAME sdr_config_telemetry_test COMMAND sdr_config_telemetry_test)

    add_executable(sdr_stream_session_test tests/integration/stream_session_test.cpp)
    target_link_libraries(sdr_stream_session_test PRIVATE sdr_streaming_core sdr_devices_core sdr_dsp_core sdr_platform_telemetry)
    add_test(NAME sdr_stream_session_test COMMAND sdr_stream_session_test)

    add_executable(sdr_sample_format_converter_test tests/integration/sample_format_converter_test.cpp)
    target_link_libraries(sdr_sample_format_converter_test PRIVATE sdr_dsp_convert)
    add_test(NAME sdr_sample_format_converter_test COMMAND sdr_sample_format_converter_test)

    add_executable(sdr_stream_packet_test tests/integration/stream_packet_test.cpp)
    target_link_libraries(sdr_stream_packet_test PRIVATE sdr_streaming_core sdr_devices_core sdr_devices_fake sdr_platform_telemetry)
    add_test(NAME sdr_stream_packet_test COMMAND sdr_stream_packet_test)

    add_executable(sdr_callback_ingest_adapter_test tests/integration/callback_ingest_adapter_test.cpp)
    target_link_libraries(sdr_callback_ingest_adapter_test PRIVATE sdr_streaming_ingest sdr_platform_telemetry)
    add_test(NAME sdr_callback_ingest_adapter_test COMMAND sdr_callback_ingest_adapter_test)

    add_executable(sdr_psd_estimator_test tests/integration/psd_estimator_test.cpp)
    target_link_libraries(sdr_psd_estimator_test PRIVATE sdr_dsp_spectrum)
    add_test(NAME sdr_psd_estimator_test COMMAND sdr_psd_estimator_test)

    add_executable(sdr_overlap_psd_processor_test tests/integration/overlap_psd_processor_test.cpp)
    target_link_libraries(sdr_overlap_psd_processor_test PRIVATE sdr_dsp_spectrum)
    add_test(NAME sdr_overlap_psd_processor_test COMMAND sdr_overlap_psd_processor_test)

    add_executable(sdr_noise_floor_estimator_test tests/integration/noise_floor_estimator_test.cpp)
    target_link_libraries(sdr_noise_floor_estimator_test PRIVATE sdr_dsp_statistics)
    add_test(NAME sdr_noise_floor_estimator_test COMMAND sdr_noise_floor_estimator_test)

    add_executable(sdr_detector_runtime_test tests/integration/detector_runtime_test.cpp)
    target_link_libraries(sdr_detector_runtime_test PRIVATE sdr_detection_core sdr_detection_fixed_threshold sdr_detection_ca_cfar sdr_dsp_spectrum sdr_platform_telemetry)
    add_test(NAME sdr_detector_runtime_test COMMAND sdr_detector_runtime_test)


    add_executable(sdr_os_cfar_detector_test tests/integration/os_cfar_detector_test.cpp)
    target_link_libraries(sdr_os_cfar_detector_test PRIVATE sdr_detection_os_cfar sdr_detection_core sdr_dsp_spectrum)
    add_test(NAME sdr_os_cfar_detector_test COMMAND sdr_os_cfar_detector_test)

    add_executable(sdr_event_postprocessor_test tests/integration/event_postprocessor_test.cpp)
    target_link_libraries(sdr_event_postprocessor_test PRIVATE sdr_detection_postprocess sdr_detection_core)
    add_test(NAME sdr_event_postprocessor_test COMMAND sdr_event_postprocessor_test)

    add_executable(sdr_detector_preset_test tests/integration/detector_preset_test.cpp)
    target_link_libraries(sdr_detector_preset_test PRIVATE sdr_detection_presets)
    add_test(NAME sdr_detector_preset_test COMMAND sdr_detector_preset_test)

    add_executable(sdr_record_replay_test tests/integration/record_replay_test.cpp)
    target_link_libraries(sdr_record_replay_test PRIVATE sdr_recording_core sdr_recording_replay sdr_detection_fixed_threshold sdr_detection_core sdr_dsp_core sdr_dsp_spectrum)
    add_test(NAME sdr_record_replay_test COMMAND sdr_record_replay_test)

    add_executable(sdr_analytics_schema_test tests/integration/analytics_schema_test.cpp)
    target_link_libraries(sdr_analytics_schema_test PRIVATE sdr_analytics_db sdr_analytics_core sdr_detection_core)
    add_test(NAME sdr_analytics_schema_test COMMAND sdr_analytics_schema_test)

    add_executable(sdr_sqlite_store_test tests/integration/sqlite_store_test.cpp)
    target_link_libraries(sdr_sqlite_store_test PRIVATE sdr_analytics_db sdr_analytics_core SQLite::SQLite3)
    add_test(NAME sdr_sqlite_store_test COMMAND sdr_sqlite_store_test)

    add_executable(sdr_scan_scheduler_test tests/integration/scan_scheduler_test.cpp)
    target_link_libraries(sdr_scan_scheduler_test PRIVATE sdr_scanning_core sdr_detection_core)
    add_test(NAME sdr_scan_scheduler_test COMMAND sdr_scan_scheduler_test)

    add_executable(sdr_signal_classifier_test tests/integration/signal_classifier_test.cpp)
    target_link_libraries(sdr_signal_classifier_test PRIVATE sdr_platform_intelligence)
    add_test(NAME sdr_signal_classifier_test COMMAND sdr_signal_classifier_test)

    add_executable(sdr_decoder_arbitration_test tests/integration/decoder_arbitration_test.cpp)
    target_link_libraries(sdr_decoder_arbitration_test PRIVATE sdr_platform_intelligence)
    add_test(NAME sdr_decoder_arbitration_test COMMAND sdr_decoder_arbitration_test)

    add_executable(sdr_smart_scan_scheduler_test tests/integration/smart_scan_scheduler_test.cpp)
    target_link_libraries(sdr_smart_scan_scheduler_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_smart_scan_scheduler_test COMMAND sdr_smart_scan_scheduler_test)

    add_executable(sdr_geo_timing_service_test tests/integration/geo_timing_service_test.cpp)
    target_link_libraries(sdr_geo_timing_service_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_geo_timing_service_test COMMAND sdr_geo_timing_service_test)

    add_executable(sdr_satellite_pass_service_test tests/integration/satellite_pass_service_test.cpp)
    target_link_libraries(sdr_satellite_pass_service_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_satellite_pass_service_test COMMAND sdr_satellite_pass_service_test)

    add_executable(sdr_transmission_window_database_test tests/integration/transmission_window_database_test.cpp)
    target_link_libraries(sdr_transmission_window_database_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_transmission_window_database_test COMMAND sdr_transmission_window_database_test)

    add_executable(sdr_voice_routing_service_test tests/integration/voice_routing_service_test.cpp)
    target_link_libraries(sdr_voice_routing_service_test PRIVATE sdr_platform_audio)
    add_test(NAME sdr_voice_routing_service_test COMMAND sdr_voice_routing_service_test)

    add_executable(sdr_weather_image_pipeline_test tests/integration/weather_image_pipeline_test.cpp)
    target_link_libraries(sdr_weather_image_pipeline_test PRIVATE sdr_platform_weather)
    add_test(NAME sdr_weather_image_pipeline_test COMMAND sdr_weather_image_pipeline_test)

    add_executable(sdr_intelligent_signal_pipeline_test tests/integration/intelligent_signal_pipeline_test.cpp)
    target_link_libraries(sdr_intelligent_signal_pipeline_test PRIVATE sdr_platform_integration sdr_platform_intelligence sdr_platform_audio)
    add_test(NAME sdr_intelligent_signal_pipeline_test COMMAND sdr_intelligent_signal_pipeline_test)

    add_executable(sdr_external_decoder_bridge_test tests/integration/external_decoder_bridge_test.cpp)
    target_link_libraries(sdr_external_decoder_bridge_test PRIVATE sdr_platform_intelligence)
    add_test(NAME sdr_external_decoder_bridge_test COMMAND sdr_external_decoder_bridge_test)

    add_executable(sdr_unknown_signal_workbench_test tests/integration/unknown_signal_workbench_test.cpp)
    target_link_libraries(sdr_unknown_signal_workbench_test PRIVATE sdr_platform_analysis)
    add_test(NAME sdr_unknown_signal_workbench_test COMMAND sdr_unknown_signal_workbench_test)

    add_executable(sdr_historical_activity_model_test tests/integration/historical_activity_model_test.cpp)
    target_link_libraries(sdr_historical_activity_model_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_historical_activity_model_test COMMAND sdr_historical_activity_model_test)

    add_executable(sdr_transmission_history_store_test tests/integration/transmission_history_store_test.cpp)
    target_link_libraries(sdr_transmission_history_store_test PRIVATE sdr_platform_timing)
    add_test(NAME sdr_transmission_history_store_test COMMAND sdr_transmission_history_store_test)

    add_executable(sdr_scan_profile_serializer_test tests/integration/scan_profile_serializer_test.cpp)
    target_link_libraries(sdr_scan_profile_serializer_test PRIVATE sdr_scanning_core)
    add_test(NAME sdr_scan_profile_serializer_test COMMAND sdr_scan_profile_serializer_test)

    add_executable(sdr_triggered_recorder_test tests/integration/triggered_recorder_test.cpp)
    target_link_libraries(sdr_triggered_recorder_test PRIVATE sdr_recording_triggers sdr_recording_core sdr_streaming_core)
    add_test(NAME sdr_triggered_recorder_test COMMAND sdr_triggered_recorder_test)

    add_executable(sdr_burst_transient_detector_test tests/integration/burst_transient_detector_test.cpp)
    target_link_libraries(sdr_burst_transient_detector_test PRIVATE sdr_detection_burst sdr_detection_transient sdr_detection_core sdr_dsp_spectrum)
    add_test(NAME sdr_burst_transient_detector_test COMMAND sdr_burst_transient_detector_test)

    add_executable(sdr_report_exporter_test tests/integration/report_exporter_test.cpp)
    target_link_libraries(sdr_report_exporter_test PRIVATE sdr_analytics_reports sdr_analytics_core)
    add_test(NAME sdr_report_exporter_test COMMAND sdr_report_exporter_test)

    add_executable(sdr_session_bundle_exporter_test tests/integration/session_bundle_exporter_test.cpp)
    target_link_libraries(sdr_session_bundle_exporter_test PRIVATE sdr_analytics_reports sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_session_bundle_exporter_test COMMAND sdr_session_bundle_exporter_test)

    add_executable(sdr_support_bundle_exporter_test tests/integration/support_bundle_exporter_test.cpp)
    target_link_libraries(sdr_support_bundle_exporter_test PRIVATE sdr_platform_support sdr_platform_config sdr_platform_telemetry sdr_streaming_core)
    add_test(NAME sdr_support_bundle_exporter_test COMMAND sdr_support_bundle_exporter_test)

    add_executable(sdr_plugin_host_test tests/integration/plugin_host_test.cpp)
    target_link_libraries(sdr_plugin_host_test PRIVATE sdr_plugins_host sdr_plugins_samples sdr_plugins_shared sdr_platform_telemetry sdr_detection_core sdr_dsp_spectrum)
    add_test(NAME sdr_plugin_host_test COMMAND sdr_plugin_host_test)

    add_executable(sdr_dynamic_plugin_loader_test tests/integration/dynamic_plugin_loader_test.cpp)
    target_link_libraries(sdr_dynamic_plugin_loader_test PRIVATE sdr_plugins_host sdr_plugins_shared sdr_platform_telemetry sdr_detection_core sdr_dsp_spectrum)
    add_test(NAME sdr_dynamic_plugin_loader_test COMMAND sdr_dynamic_plugin_loader_test)

    add_executable(sdr_segmented_recording_test tests/integration/segmented_recording_test.cpp)
    target_link_libraries(sdr_segmented_recording_test PRIVATE sdr_recording_core sdr_streaming_core)
    add_test(NAME sdr_segmented_recording_test COMMAND sdr_segmented_recording_test)

    add_executable(sdr_query_service_test tests/integration/query_service_test.cpp)
    target_link_libraries(sdr_query_service_test PRIVATE sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_query_service_test COMMAND sdr_query_service_test)

    add_executable(sdr_threshold_trace_export_test tests/integration/threshold_trace_export_test.cpp)
    target_link_libraries(sdr_threshold_trace_export_test PRIVATE sdr_recording_replay sdr_detection_core)
    add_test(NAME sdr_threshold_trace_export_test COMMAND sdr_threshold_trace_export_test)


    add_executable(sdr_session_c_api_test tests/integration/session_c_api_test.cpp)
    target_link_libraries(sdr_session_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_session_c_api_test COMMAND sdr_session_c_api_test)

    add_executable(sdr_rtl_backend_probe_test tests/integration/rtl_backend_probe_test.cpp)
    target_link_libraries(sdr_rtl_backend_probe_test PRIVATE sdr_devices_rtl sdr_devices_stub sdr_devices_core)
    add_test(NAME sdr_rtl_backend_probe_test COMMAND sdr_rtl_backend_probe_test)

    add_executable(sdr_replay_session_service_test tests/integration/replay_session_service_test.cpp)
    target_link_libraries(sdr_replay_session_service_test PRIVATE sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_replay_session_service_test COMMAND sdr_replay_session_service_test)

    add_executable(sdr_trend_query_service_test tests/integration/trend_query_service_test.cpp)
    target_link_libraries(sdr_trend_query_service_test PRIVATE sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_trend_query_service_test COMMAND sdr_trend_query_service_test)

    add_executable(sdr_soapy_backend_probe_test tests/integration/soapy_backend_probe_test.cpp)
    target_link_libraries(sdr_soapy_backend_probe_test PRIVATE sdr_devices_soapy sdr_devices_stub sdr_devices_core)
    add_test(NAME sdr_soapy_backend_probe_test COMMAND sdr_soapy_backend_probe_test)

    add_executable(sdr_report_query_service_test tests/integration/report_query_service_test.cpp)
    target_link_libraries(sdr_report_query_service_test PRIVATE sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_report_query_service_test COMMAND sdr_report_query_service_test)

    add_executable(sdr_session_timeline_query_test tests/integration/session_timeline_query_test.cpp)
    target_link_libraries(sdr_session_timeline_query_test PRIVATE sdr_analytics_core sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_session_timeline_query_test COMMAND sdr_session_timeline_query_test)

    add_executable(sdr_analytics_c_api_test tests/integration/analytics_c_api_test.cpp)
    target_link_libraries(sdr_analytics_c_api_test PRIVATE sdr_analytics_interop sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_analytics_c_api_test COMMAND sdr_analytics_c_api_test)

    add_executable(sdr_replay_workspace_c_api_test tests/integration/replay_workspace_c_api_test.cpp)
    target_link_libraries(sdr_replay_workspace_c_api_test PRIVATE sdr_analytics_interop sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_replay_workspace_c_api_test COMMAND sdr_replay_workspace_c_api_test)

    add_executable(sdr_analytics_timeline_c_api_test tests/integration/analytics_timeline_c_api_test.cpp)
    target_link_libraries(sdr_analytics_timeline_c_api_test PRIVATE sdr_analytics_interop sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_analytics_timeline_c_api_test COMMAND sdr_analytics_timeline_c_api_test)

    add_executable(sdr_session_bundle_c_api_test tests/integration/session_bundle_c_api_test.cpp)
    target_link_libraries(sdr_session_bundle_c_api_test PRIVATE sdr_analytics_interop sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_session_bundle_c_api_test COMMAND sdr_session_bundle_c_api_test)

    add_executable(sdr_detector_preset_c_api_test tests/integration/detector_preset_c_api_test.cpp)
    target_link_libraries(sdr_detector_preset_c_api_test PRIVATE sdr_detection_interop sdr_detection_presets)
    add_test(NAME sdr_detector_preset_c_api_test COMMAND sdr_detector_preset_c_api_test)

    add_executable(sdr_session_scan_visualization_c_api_test tests/integration/session_scan_visualization_c_api_test.cpp)
    target_link_libraries(sdr_session_scan_visualization_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_session_scan_visualization_c_api_test COMMAND sdr_session_scan_visualization_c_api_test)

    add_executable(sdr_live_detector_runtime_c_api_test tests/integration/live_detector_runtime_c_api_test.cpp)
    target_link_libraries(sdr_live_detector_runtime_c_api_test PRIVATE sdr_streaming_interop sdr_detection_interop)
    add_test(NAME sdr_live_detector_runtime_c_api_test COMMAND sdr_live_detector_runtime_c_api_test)

    add_executable(sdr_soapy_session_c_api_test tests/integration/soapy_session_c_api_test.cpp)
    target_link_libraries(sdr_soapy_session_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_soapy_session_c_api_test COMMAND sdr_soapy_session_c_api_test)

    add_executable(sdr_airspy_hackrf_probe_test tests/integration/airspy_hackrf_probe_test.cpp)
    target_link_libraries(sdr_airspy_hackrf_probe_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_airspy_hackrf_probe_test COMMAND sdr_airspy_hackrf_probe_test)

    add_executable(sdr_airspy_hackrf_session_c_api_test tests/integration/airspy_hackrf_session_c_api_test.cpp)
    target_link_libraries(sdr_airspy_hackrf_session_c_api_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_airspy_hackrf_session_c_api_test COMMAND sdr_airspy_hackrf_session_c_api_test)

    add_executable(sdr_session_watchdog_fault_test tests/integration/session_watchdog_fault_test.cpp)
    target_link_libraries(sdr_session_watchdog_fault_test PRIVATE sdr_streaming_core sdr_devices_core sdr_platform_telemetry)
    add_test(NAME sdr_session_watchdog_fault_test COMMAND sdr_session_watchdog_fault_test)

    add_executable(sdr_session_bridge_fuzz_test tests/integration/session_bridge_fuzz_test.cpp)
    target_link_libraries(sdr_session_bridge_fuzz_test PRIVATE sdr_streaming_interop)
    add_test(NAME sdr_session_bridge_fuzz_test COMMAND sdr_session_bridge_fuzz_test)

    add_executable(sdr_analytics_bridge_fuzz_test tests/integration/analytics_bridge_fuzz_test.cpp)
    target_link_libraries(sdr_analytics_bridge_fuzz_test PRIVATE sdr_analytics_interop sdr_analytics_db SQLite::SQLite3)
    add_test(NAME sdr_analytics_bridge_fuzz_test COMMAND sdr_analytics_bridge_fuzz_test)

    add_executable(sdr_detector_bridge_fuzz_test tests/integration/detector_bridge_fuzz_test.cpp)
    target_link_libraries(sdr_detector_bridge_fuzz_test PRIVATE sdr_detection_interop sdr_detection_presets)
    add_test(NAME sdr_detector_bridge_fuzz_test COMMAND sdr_detector_bridge_fuzz_test)
endif()

add_executable(sdr_rtl_session_c_api_test tests/integration/rtl_session_c_api_test.cpp)
target_link_libraries(sdr_rtl_session_c_api_test PRIVATE sdr_streaming_interop)
add_test(NAME sdr_rtl_session_c_api_test COMMAND sdr_rtl_session_c_api_test)


# Consolidated optional modules appended during repository merge
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/decoders/core/include)
  add_library(sdr_decoders_core
      decoders/core/src/decoder_types.cpp
      decoders/core/src/decoder_registry.cpp
      decoders/core/src/decoder_runtime.cpp
      decoders/core/src/trunking_runtime.cpp)
  target_include_directories(sdr_decoders_core PUBLIC decoders/core/include)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/audio/core/include)
  add_library(sdr_audio_devices
      audio/devices/src/audio_device_provider.cpp)
  target_include_directories(sdr_audio_devices PUBLIC audio/core/include audio/devices/include)

  add_library(sdr_audio_playback
      audio/playback/src/wasapi_playback_session.cpp)
  target_include_directories(sdr_audio_playback PUBLIC audio/core/include audio/playback/include)

  add_library(sdr_audio_capture
      audio/capture/src/wasapi_capture_session.cpp)
  target_include_directories(sdr_audio_capture PUBLIC audio/core/include audio/capture/include)

  add_library(sdr_audio_bridge SHARED
      audio/interop/src/audio_c_api.cpp)
  target_include_directories(sdr_audio_bridge PUBLIC audio/core/include audio/devices/include audio/playback/include audio/interop/include)
  target_link_libraries(sdr_audio_bridge PRIVATE sdr_audio_devices sdr_audio_playback)
  if(TARGET sdr_session_bridge)
    target_include_directories(sdr_session_bridge PUBLIC audio/core/include audio/devices/include audio/playback/include dsp/demod/include)
    target_link_libraries(sdr_session_bridge PRIVATE sdr_audio_devices sdr_audio_playback)
  endif()
  set_target_properties(sdr_audio_bridge PROPERTIES PREFIX "" OUTPUT_NAME "sdr_audio_bridge")

  add_executable(audio_runtime_smoke tests/audio_runtime_smoke.cpp)
  target_include_directories(audio_runtime_smoke PRIVATE dsp/demod/include)
  target_link_libraries(audio_runtime_smoke PRIVATE sdr_audio_devices sdr_audio_playback)
endif()
