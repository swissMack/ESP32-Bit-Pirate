#include "OledFrame.h"

#include "Boards/Common/Views/Font5x7.h"

std::array<uint8_t, 128> OledFrame::renderRow(const std::string& text) {
    std::array<uint8_t, 128> out{};
    for (size_t cell = 0; cell < kColumns && cell < text.size(); cell++) {
        uint8_t c = static_cast<uint8_t>(text[cell]);
        if (c < 0x20 || c > 0x7E) c = '?';
        for (size_t col = 0; col < 5; col++) out[cell * 6 + col] = FONT5X7[c - 0x20][col];
    }
    return out;
}
