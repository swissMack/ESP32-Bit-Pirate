#pragma once

#include <string>
#include <vector>

#include "Models/PinoutConfig.h"

// A mode's pins as the status displays show them, named by the Bus Pirate 6
// loom wire they land on in the ESP32 Bit Pirate Dock (red VOUT on VIO).
struct LoomPin {
    std::string name;     // signal: last word of the mapping's name, e.g. "SDA"
    std::string number;   // GPIO number as text, e.g. "13"
};

// Lines "<NAME> GPIO <n>[ ...]" of the pinout; other lines are skipped.
std::vector<LoomPin> parseLoomPins(const PinoutConfig& config);
// GPIO13 is IO0 ... GPIO15 is IO7; a GPIO not on the dock's header is "G<n>".
std::string loomLabel(const std::string& gpio);
// Wire colour of a loom label (VOUT, IO0..IO7, GND), as the app's BP6_CABLE.
// "" for anything else.
std::string loomColour(const std::string& label);
