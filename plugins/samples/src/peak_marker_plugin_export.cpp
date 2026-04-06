#include "sdr/plugins/samples/peak_marker_plugin.hpp"
extern "C" sdr::plugins::sdk::IDetectorPlugin* sdr_create_detector_plugin() { return new sdr::plugins::samples::PeakMarkerPlugin(); }
