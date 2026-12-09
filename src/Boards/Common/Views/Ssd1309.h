#pragma once

#include <array>
#include <stdint.h>

#include "Boards/Common/Views/II2cBus.h"
#include "Models/OledScreen.h"

// 2.42" 128x64 SSD1309 OLED on I2C ("2.42OLED-IIC"), text only. Rows are
// sent one 8-pixel page at a time, and only when their pixels changed.
class Ssd1309 {
public:
    explicit Ssd1309(II2cBus& bus);

    // Probes 0x3C then 0x3D, sends the init sequence and clears the screen.
    // False = no display answered (or it stopped answering during init).
    bool begin();
    bool present() const;
    uint8_t address() const;
    // False if absent or on a NACK that survived the retries. After a failure
    // the display may have lost power, so the next call re-probes, re-inits
    // and resends every row.
    bool writeRows(const OledScreen& screen);
    // Finds the display if none was found yet, re-sends the init sequence
    // (without "display off", so a running screen does not blink) and redraws
    // every row. Called periodically: the bus cannot always tell that the
    // display lost power, and a re-powered SSD1309 sits blank and switched off.
    bool refresh(const OledScreen& screen);

private:
    bool send(const uint8_t* data, size_t len);   // up to 3 tries
    bool findDisplay();                           // probe 0x3C then 0x3D
    using Pixels = std::array<uint8_t, 128>;
    bool writeRow(uint8_t row, const Pixels& pixels);

    II2cBus& bus;
    uint8_t addr = 0;
    bool found = false;
    bool needsInit = false;   // a write failed: init again before the next one
    std::array<Pixels, 8> shown{};   // what each row last showed, as pixels
    std::array<bool, 8> valid{};
};
