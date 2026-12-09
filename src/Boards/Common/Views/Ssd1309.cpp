#include "Ssd1309.h"

#include "Boards/Common/Views/OledFrame.h"

namespace {
constexpr uint8_t CONTROL_COMMANDS = 0x00;
constexpr uint8_t CONTROL_DATA = 0x40;

// SSD1309: no 0x8D charge pump (the module has its own boost converter).
// Page addressing; A1/C8 = segment remap + COM scan reversed (swap to A0/C0
// if the panel shows upside down).
const uint8_t INIT[] = {
    CONTROL_COMMANDS,
    0xAE,        // display off
    0xD5, 0xA0,  // clock divide / oscillator
    0xA8, 0x3F,  // multiplex 64
    0xD3, 0x00,  // display offset 0
    0x40,        // start line 0
    0x20, 0x02,  // page addressing mode
    0xA1,        // segment remap
    0xC8,        // COM scan direction
    0xDA, 0x12,  // COM pins: alternative
    0x81, 0x7F,  // contrast
    0xD9, 0xF1,  // pre-charge
    0xDB, 0x34,  // VCOMH deselect
    0xA4,        // follow RAM
    0xA6,        // normal (not inverted)
    0xAF,        // display on
};
}

Ssd1309::Ssd1309(II2cBus& bus) : bus(bus) {}

bool Ssd1309::send(const uint8_t* data, size_t len) {
    for (uint8_t attempt = 0; attempt < 3; attempt++) {
        if (bus.write(addr, data, len)) return true;
        bus.recover();
    }
    return false;
}

bool Ssd1309::findDisplay() {
    for (uint8_t a : {uint8_t(0x3C), uint8_t(0x3D)}) {
        if (bus.probe(a)) {
            addr = a;
            return true;
        }
    }
    return false;
}

bool Ssd1309::begin() {
    found = false;
    needsInit = false;
    valid.fill(false);
    if (!findDisplay()) return false;
    if (!send(INIT, sizeof(INIT))) return false;
    found = true;
    OledScreen blank;
    blank.fill(std::string());
    writeRows(blank);
    return true;
}

bool Ssd1309::refresh(const OledScreen& screen) {
    if (!found) {
        if (!findDisplay()) return false;
        found = true;
    }
    // INIT without its leading 0xAE (display off): control byte, then the rest.
    uint8_t cmds[sizeof(INIT) - 1];
    cmds[0] = CONTROL_COMMANDS;
    for (size_t i = 2; i < sizeof(INIT); i++) cmds[i - 1] = INIT[i];
    if (!send(cmds, sizeof(cmds))) {
        needsInit = true;
        return false;
    }
    needsInit = false;
    valid.fill(false);
    return writeRows(screen);
}

bool Ssd1309::present() const { return found; }
uint8_t Ssd1309::address() const { return addr; }

bool Ssd1309::writeRow(uint8_t row, const Pixels& pixels) {
    const uint8_t cmd[] = {CONTROL_COMMANDS, uint8_t(0xB0 + row), 0x00, 0x10};
    if (!send(cmd, sizeof(cmd))) return false;
    uint8_t data[129];
    data[0] = CONTROL_DATA;
    for (size_t i = 0; i < pixels.size(); i++) data[i + 1] = pixels[i];
    return send(data, sizeof(data));
}

bool Ssd1309::writeRows(const OledScreen& screen) {
    if (!found) return false;
    if (needsInit) {
        if (!bus.probe(addr) || !send(INIT, sizeof(INIT))) return false;
        needsInit = false;
        valid.fill(false);   // a re-powered panel's RAM is undefined
    }
    for (uint8_t row = 0; row < 8; row++) {
        Pixels pixels = OledFrame::renderRow(screen[row]);
        if (valid[row] && shown[row] == pixels) continue;
        valid[row] = false;
        if (!writeRow(row, pixels)) {
            needsInit = true;
            return false;
        }
        shown[row] = pixels;
        valid[row] = true;
    }
    return true;
}
