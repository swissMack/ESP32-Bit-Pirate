#include "Lcd1602.h"

#include <Arduino.h>

namespace {
constexpr uint8_t RS = 0x01;
constexpr uint8_t EN = 0x04;
constexpr uint8_t BACKLIGHT = 0x08;
}

// A port write sets all eight PCF8574 outputs at once, so repeating it is
// harmless: retry a few times before calling it failed. On the marginal
// 3.3 V-into-5 V bus with only internal pull-ups, one miss in many is normal.
bool Lcd1602::sendPort(uint8_t value) {
    for (uint8_t attempt = 0; attempt < 3; attempt++) {
        if (bus.write(addr, &value, 1)) return true;
        bus.recover();
    }
    return false;
}

bool Lcd1602::readPort(uint8_t& value) {
    return bus.read(addr, &value, 1);
}

// Latches one nibble already placed on P4..P7 (plus RS/backlight bits).
bool Lcd1602::pulse(uint8_t bits) {
    // RS/data settle with E low first (tAS), then E rises, then falls.
    bool ok = sendPort(bits & ~EN);
    ok = sendPort(bits | EN) && ok;  // each I2C write is far longer than 450 ns
    ok = sendPort(bits & ~EN) && ok;
    delayMicroseconds(50);           // most commands need > 37 us
    return ok;
}

bool Lcd1602::sendNibble(uint8_t nibble, bool rs) {
    return pulse(((nibble & 0x0F) << 4) | BACKLIGHT | (rs ? RS : 0));
}

bool Lcd1602::sendByte(uint8_t value, bool rs) {
    bool ok = sendNibble(value >> 4, rs);
    return sendNibble(value & 0x0F, rs) && ok;
}

bool Lcd1602::initLcd() {
    delay(50);                       // power-up, > 40 ms
    bool ok = sendPort(BACKLIGHT);
    ok = sendNibble(0x3, false) && ok;
    delay(5);                        // > 4.1 ms
    ok = sendNibble(0x3, false) && ok;
    delayMicroseconds(150);          // > 100 us
    ok = sendNibble(0x3, false) && ok;
    delayMicroseconds(150);
    ok = sendNibble(0x2, false) && ok;   // switch to 4-bit
    delayMicroseconds(150);
    ok = sendByte(0x28, false) && ok;    // 4-bit, 2 lines, 5x8
    ok = sendByte(0x0C, false) && ok;    // display on, no cursor
    ok = sendByte(0x06, false) && ok;    // increment, no shift
    ok = sendByte(0x01, false) && ok;    // clear
    delay(2);                            // clear takes ~1.52 ms
    return ok;
}

bool Lcd1602::begin(uint8_t sdaPin, uint8_t sclPin) {
    found = false;
    bus.begin(sdaPin, sclPin);
    bus.recover();
    // The released lines use the ESP32's internal pull-ups, so external ones
    // are optional; the address probe plus the port read-back below are what
    // prove an LCD is there.
    if (!bus.busHasPullups()) return false;   // nothing attached, or no pull-ups
    for (uint8_t a : {uint8_t(0x27), uint8_t(0x3F)}) {
        if (!bus.probe(a)) continue;
        addr = a;
        // ACK alone is not proof: a port write must read back (P3 masked).
        uint8_t back = 0;
        const uint8_t pattern = 0xA0 | BACKLIGHT;
        if (!sendPort(pattern) || !readPort(back) ||
            (back & ~BACKLIGHT) != (pattern & ~BACKLIGHT)) continue;
        // The read-back proved the chip is there; a failed init is retried
        // and never hides the LCD for the rest of the session.
        found = true;
        for (uint8_t attempt = 0; attempt < 3 && !initLcd(); attempt++) {}
        return found;
    }
    return false;
}

bool Lcd1602::present() const { return found; }
uint8_t Lcd1602::address() const { return addr; }

bool Lcd1602::write(const LcdScreen& screen) {
    if (!found) return false;
    bool ok = true;
    for (uint8_t row = 0; row < 2; row++) {
        ok = sendByte(row == 0 ? 0x80 : 0xC0, false) && ok;   // set DDRAM address
        const std::string& line = screen[row];
        for (uint8_t i = 0; i < 16; i++) {
            char c = i < line.size() ? line[i] : ' ';
            ok = sendByte((uint8_t)c, true) && ok;
        }
    }
    return ok;
}

uint32_t Lcd1602::selfTest(uint32_t rounds) {
    if (!found) return rounds;
    uint32_t bad = 0;
    for (uint32_t i = 0; i < rounds; i++) {
        // E low and RW low always; alternate data nibbles and RS. The LCD only
        // latches on the E falling edge, so it ignores all of this.
        uint8_t nibble = (i & 1) ? 0x5 : 0xA;
        if (i & 2) nibble = (uint8_t)~nibble & 0x0F;
        uint8_t pattern = (nibble << 4) | BACKLIGHT | ((i & 4) ? RS : 0);
        uint8_t back = 0;
        // P3 is masked out: on the FC-113 it drives an NPN base through a
        // resistor, so the weak PCF8574 pull-up sags and P3 can read back 0.
        if (!sendPort(pattern) || !readPort(back) ||
            (back & ~BACKLIGHT) != (pattern & ~BACKLIGHT)) bad++;
    }
    sendPort(BACKLIGHT);             // restore idle: E low, backlight on
    return bad;
}
