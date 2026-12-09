#include "LoomPins.h"

std::vector<LoomPin> parseLoomPins(const PinoutConfig& config) {
    static const std::string marker = " GPIO ";
    std::vector<LoomPin> pins;
    for (const auto& m : config.getMappings()) {
        size_t pos = m.find(marker);
        if (pos == std::string::npos || pos == 0) continue;
        // Leading digits only: PinoutTransformer may append " ..." to a line.
        size_t start = pos + marker.size();
        size_t end = start;
        while (end < m.size() && m[end] >= '0' && m[end] <= '9') end++;
        if (end == start) continue;
        std::string num = m.substr(start, end - start);
        std::string name = m.substr(0, pos);
        size_t sp = name.rfind(' ');
        if (sp != std::string::npos) name = name.substr(sp + 1);  // multi-word: last word
        if (name.empty()) continue;
        pins.push_back({name, num});
    }
    return pins;
}

std::string loomLabel(const std::string& gpio) {
    static const char* const loom[][2] = {
        {"13", "IO0"}, {"12", "IO1"}, {"11", "IO2"}, {"10", "IO3"},
        {"18", "IO4"}, {"17", "IO5"}, {"16", "IO6"}, {"15", "IO7"},
    };
    for (const auto& entry : loom) {
        if (gpio == entry[0]) return entry[1];
    }
    return "G" + gpio;
}

std::string loomColour(const std::string& label) {
    // Must match buspirate/boards/bp6.py BP6_CABLE (checked by busPirate's
    // tests/test_bitpirate_oled_patch.py).
    static const char* const colours[][2] = {
        {"VOUT", "red"}, {"IO0", "orange"}, {"IO1", "yellow"}, {"IO2", "green"},
        {"IO3", "blue"}, {"IO4", "purple"}, {"IO5", "brown"}, {"IO6", "grey"},
        {"IO7", "white"}, {"GND", "black"},
    };
    for (const auto& entry : colours) {
        if (label == entry[0]) return entry[1];
    }
    return "";
}
