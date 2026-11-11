#pragma once

#include <stdint.h>

#include "Transformers/LcdScreenTransformer.h"

// 16x2 HD44780 LCD behind an FC-113 PCF8574 I2C backpack, driven by bit-banged
// I2C on two plain GPIOs. It deliberately avoids Wire/Wire1: both hardware I2C
// controllers belong to the I2C mode and the sensors.
//
// Open drain is emulated: high = pin as INPUT (external 3V3 pull-ups),
// low = OUTPUT driving LOW. About 5 us per half period (under 100 kHz).
//
// PCF8574 bits (FC-113): P0 RS, P1 RW (always 0), P2 E, P3 backlight (always
// on), P4..P7 D4..D7.
class Lcd1602 {
public:
    // Probes 0x27 then 0x3F and initialises the LCD. False = no backpack.
    bool begin(uint8_t sdaPin, uint8_t sclPin);
    bool present() const;
    // Whole-screen write. False on any NACK.
    bool write(const LcdScreen& screen);
    // Writes and reads back a pattern on the PCF8574 port with E low, so the
    // LCD itself is untouched. Returns mismatches plus NACKs.
    uint32_t selfTest(uint32_t rounds);
    uint8_t address() const;

private:
    void busFree();
    bool busHasPullups();
    void recoverBus();
    void sdaHigh();
    void sdaLow();
    void sclHigh();
    void sclLow();
    bool start();
    void stop();
    bool writeByteBus(uint8_t value);   // true = ACK
    uint8_t readByteBus(bool ack);
    bool probe(uint8_t addr);
    bool sendPort(uint8_t value);
    bool readPort(uint8_t& value);
    bool pulse(uint8_t nibbleBits);
    bool sendNibble(uint8_t nibble, bool rs);
    bool sendByte(uint8_t value, bool rs);
    bool initLcd();

    uint8_t sda = 0;
    uint8_t scl = 0;
    uint8_t addr = 0;
    bool found = false;
};
