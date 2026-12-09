#pragma once

#include <stddef.h>
#include <stdint.h>

#include "Boards/Common/Views/II2cBus.h"

// Bit-banged I2C master on two plain GPIOs, for the status display. It
// deliberately avoids Wire/Wire1: both hardware I2C controllers belong to the
// I2C mode and the sensors.
//
// Open drain is emulated: high = pin as INPUT_PULLUP (the ESP32's own ~45 kOhm
// pull-ups, plus any on the display board), low = OUTPUT driving LOW.
// About 20 us per half period (~25 kHz).
class SoftI2c final : public II2cBus {
public:
    // Remembers the pins and releases both lines high.
    void begin(uint8_t sdaPin, uint8_t sclPin);
    // True if both lines idle high once released.
    bool busHasPullups();
    // Frees a slave that holds SDA low: up to 9 SCL clocks, then a STOP.
    void recover() override;
    // Address-only transaction. True = ACK.
    bool probe(uint8_t addr7) override;
    // START, address (write), bytes, STOP. True only if every byte ACKed;
    // stops sending at the first NACK.
    bool write(uint8_t addr7, const uint8_t* data, size_t len) override;
    // START, address (read), bytes (ACK all but the last), STOP.
    bool read(uint8_t addr7, uint8_t* data, size_t len);

private:
    void busFree();
    void sdaHigh();
    void sdaLow();
    void sclHigh();
    void sclLow();
    void start();
    void stop();
    bool writeByte(uint8_t value);   // true = ACK
    uint8_t readByte(bool ack);

    uint8_t sda = 0;
    uint8_t scl = 0;
};
