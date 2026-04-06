#pragma once

#include <string>
#include <vector>

namespace sdr::decoders {

inline std::vector<std::string> suggested_decoder_ids(const std::string& label) {
    if (label == "weather_satellite_image_candidate") {
        return {"weather_apt", "sstv"};
    }
    if (label == "sstv_candidate") {
        return {"sstv"};
    }
    if (label == "fsk_afsk_candidate") {
        return {"aprs"};
    }
    if (label == "digital_burst_candidate") {
        return {"aprs"};
    }
    if (label == "narrowband_fm_candidate" || label == "wideband_fm_candidate") {
        return {};
    }
    return {};
}

} // namespace sdr::decoders
