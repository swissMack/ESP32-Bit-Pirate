#pragma once

#include <string>
#include <vector>

#include "Enums/TerminalTypeEnum.h"
#include "Models/OledScreen.h"
#include "Models/PinoutConfig.h"

// Pure text layout for the 2.42" 128x64 status OLED: 8 rows of exactly 21
// characters. No hardware, no Arduino headers.
class OledScreenTransformer {
public:
    static OledScreen splash(const std::string& version);
    static OledScreen connection(TerminalTypeEnum type, const std::string& ip);
    static OledScreen adapter(const std::string& name);

    // One row per used loom pin ("IO0 orange SDA"), then GND and VIO.
    // Empty vector = the mode has no pins; the caller shows connection().
    static std::vector<OledScreen> pinPages(const PinoutConfig& config);
    static std::string loomColour(const std::string& loomLabel);
};
