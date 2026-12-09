#pragma once

#include <array>
#include <stdint.h>
#include <string>

// Pure text-to-pixels for one 8-pixel-high row of the 128x64 OLED.
class OledFrame {
public:
    static constexpr size_t kColumns = 21;   // 21 cells x 6 px = 126 px
    // 128 column bytes (bit 0 = top): each cell is a 5x7 glyph plus a blank
    // column; text past 21 characters is cut; columns 126 and 127 stay blank.
    // Bytes outside 0x20..0x7E draw as '?'.
    static std::array<uint8_t, 128> renderRow(const std::string& text);
};
