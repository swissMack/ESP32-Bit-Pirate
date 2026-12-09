#include "OledScreenTransformer.h"

#include <algorithm>

#include "Transformers/LoomPins.h"

namespace oled_layout {

constexpr size_t kWidth = 21;
constexpr size_t kPinsOnSinglePage = 5;   // + title, GND, VIO = 8 rows
constexpr size_t kPinsPerPage = 6;        // + title, one spare row

// Cut to `width`, then pad with spaces to `width`.
std::string fit(const std::string& s, size_t width) {
    std::string out = s.substr(0, width);
    out.resize(width, ' ');
    return out;
}

OledScreen screen(const std::vector<std::string>& rows) {
    OledScreen s;
    for (size_t i = 0; i < s.size(); i++) s[i] = fit(i < rows.size() ? rows[i] : "", kWidth);
    return s;
}

// "IO0 orange SDA": label (4), colour (7), signal (10).
std::string row(const std::string& label, const std::string& colour, const std::string& signal) {
    return fit(label, 4) + fit(colour, 7) + fit(signal, 10);
}

std::string pinRow(const LoomPin& p) {
    std::string label = loomLabel(p.number);
    return row(label, loomColour(label), p.name);
}

}  // namespace oled_layout

using namespace oled_layout;

OledScreen OledScreenTransformer::splash(const std::string& version) {
    return screen({"Bit Pirate", version});
}

OledScreen OledScreenTransformer::connection(TerminalTypeEnum type, const std::string& ip) {
    bool wifi = (type == TerminalTypeEnum::WiFiAp || type == TerminalTypeEnum::WiFiClient);
    if (!wifi || ip.empty() || ip == "0.0.0.0") return screen({"Bit Pirate", "", "USB"});
    return screen({"Bit Pirate", "", "WiFi", ip});
}

OledScreen OledScreenTransformer::adapter(const std::string& name) {
    return screen({name});
}

std::string OledScreenTransformer::loomColour(const std::string& label) {
    return ::loomColour(label);
}

std::vector<OledScreen> OledScreenTransformer::pinPages(const PinoutConfig& config) {
    std::vector<OledScreen> pages;
    auto pins = parseLoomPins(config);
    if (pins.empty()) return pages;
    const std::string mode = config.getMode();
    const std::string gnd = row("GND", loomColour("GND"), "");
    const std::string vio = row("VIO", loomColour("VOUT"), "");

    // LED strips are treated as 3-wire (WS2812 / NeoPixel: 5V, GND, DATA),
    // the only kind this build drives: the clock pin is not shown, 5V is.
    if (mode == "LED") {
        auto it = std::find_if(pins.begin(), pins.end(), [](const LoomPin& p) { return p.name == "DATA"; });
        if (it == pins.end()) return pages;
        pages.push_back(screen({mode, pinRow(*it), gnd, "5V  DevKit 5V pin"}));
        return pages;
    }

    if (pins.size() <= kPinsOnSinglePage) {
        std::vector<std::string> rows{mode};
        for (const auto& p : pins) rows.push_back(pinRow(p));
        rows.push_back(gnd);
        rows.push_back(vio);
        pages.push_back(screen(rows));
        return pages;
    }

    // Too many for one screen: 6 pins per page, GND and VIO after the last
    // pin, on an extra page if the last one has no room for both.
    std::vector<std::vector<std::string>> bodies;
    for (size_t i = 0; i < pins.size(); i += kPinsPerPage) {
        std::vector<std::string> body;
        for (size_t k = i; k < pins.size() && k < i + kPinsPerPage; k++) body.push_back(pinRow(pins[k]));
        bodies.push_back(body);
    }
    if (bodies.back().size() + 2 > 7) bodies.push_back({});
    bodies.back().push_back(gnd);
    bodies.back().push_back(vio);

    for (size_t i = 0; i < bodies.size(); i++) {
        std::vector<std::string> rows{mode + " " + std::to_string(i + 1) + "/" + std::to_string(bodies.size())};
        rows.insert(rows.end(), bodies[i].begin(), bodies[i].end());
        pages.push_back(screen(rows));
    }
    return pages;
}
