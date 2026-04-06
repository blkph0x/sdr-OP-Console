#include "sdr/platform/timing/transmission_window_database.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform::timing;

int main() {
    TransmissionWindowDatabase database;
    database.add_rule({"Morning WX", 137100000.0, 300, 600, true, false, 2.0});
    database.add_rule({"Night utility", 7100000.0, 1200, 180, false, true, 1.5});

    ReceiverLocation location {-33.8688, 151.2093, 50.0, "gps"};
    const auto morning = database.active_windows(400, 100, location);
    if (morning.empty() || morning.front().frequency_hz != 137100000.0) {
        std::cerr << "Expected daylight window\n";
        return EXIT_FAILURE;
    }

    std::cout << "window database ok\n";
    return EXIT_SUCCESS;
}
