#pragma once

#include <array>
#include <string>
#include <vector>

#include "Enums/TerminalTypeEnum.h"
#include "Models/PinoutConfig.h"

// Two lines of exactly 16 characters each.
using LcdScreen = std::array<std::string, 2>;

// Pure text layout for the 16x2 status LCD. No hardware, no Arduino headers.
class LcdScreenTransformer {
public:
    static LcdScreen splash(const std::string& version);
    static LcdScreen connection(TerminalTypeEnum type, const std::string& ip);
    static LcdScreen adapter(const std::string& name);

    // Empty vector = the mode has no pins; the caller shows connection().
    static std::vector<LcdScreen> pinPages(const PinoutConfig& config);
};
