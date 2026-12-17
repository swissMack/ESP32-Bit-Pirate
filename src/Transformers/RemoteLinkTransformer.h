#pragma once

#include <string>
#include <vector>

#include "Enums/TerminalTypeEnum.h"
#include "Models/PinoutConfig.h"

// What the screen asked for, from one line it sent.
enum class RemoteRequest { None, Hello, Hiz };

// Builds and reads the lines of the touch-screen link (busPirate repo,
// docs/superpowers/plans/2026-12-17-bitpirate-touch-display.md, "Link
// protocol"): text lines "BP1|<kind>|<field>|...", at most 200 bytes, sent
// with "\n". Pure: no Arduino, so the native tests cover it.
class RemoteLinkTransformer {
public:
    static constexpr size_t MAX_LINE = 200;

    // "BP1|MODE|I2C|SDA GPIO 13|SCL GPIO 12": the PinoutTransformer mappings
    // as they are; whole mappings are dropped from the end to stay in 200.
    static std::string mode(const PinoutConfig& config);
    // "BP1|CONN|USB", "BP1|CONN|WIFI|<ip>"
    static std::string conn(TerminalTypeEnum type, const std::string& info);
    // "BP1|ADAPTER|<name>|<description>|<detail>..."
    static std::string adapter(const std::string& name, const std::string& description,
                               const std::vector<std::string>& details);
    static std::string heartbeat();  // "BP1|HB"
    static RemoteRequest parse(const std::string& line);
};
