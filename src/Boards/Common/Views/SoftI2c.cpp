#include "SoftI2c.h"

#include <Arduino.h>

namespace {
// Half an I2C clock period. 20 us (~25 kHz) gives the ESP32's own ~45 kOhm
// pull-ups time to raise the lines; no external pull-ups are needed.
constexpr uint8_t HALF_US = 20;
}

void SoftI2c::sdaHigh() { pinMode(sda, INPUT_PULLUP); }
void SoftI2c::sdaLow() { digitalWrite(sda, LOW); pinMode(sda, OUTPUT); }
void SoftI2c::sclHigh() { pinMode(scl, INPUT_PULLUP); }
void SoftI2c::sclLow() { digitalWrite(scl, LOW); pinMode(scl, OUTPUT); }

void SoftI2c::begin(uint8_t sdaPin, uint8_t sclPin) {
    sda = sdaPin;
    scl = sclPin;
    busFree();
}

void SoftI2c::busFree() {
    sdaHigh();
    sclHigh();
}

void SoftI2c::start() {
    sdaHigh();
    sclHigh();
    delayMicroseconds(HALF_US);
    sdaLow();
    delayMicroseconds(HALF_US);
    sclLow();
}

void SoftI2c::stop() {
    sdaLow();
    delayMicroseconds(HALF_US);
    sclHigh();
    delayMicroseconds(HALF_US);
    sdaHigh();
    delayMicroseconds(HALF_US);
}

bool SoftI2c::writeByte(uint8_t value) {
    for (uint8_t i = 0; i < 8; i++) {
        if (value & 0x80) sdaHigh(); else sdaLow();
        value <<= 1;
        delayMicroseconds(HALF_US);
        sclHigh();
        delayMicroseconds(HALF_US);
        sclLow();
    }
    sdaHigh();                       // release for the ACK bit
    delayMicroseconds(HALF_US);
    sclHigh();
    delayMicroseconds(HALF_US);
    bool ack = digitalRead(sda) == LOW;
    sclLow();
    return ack;
}

uint8_t SoftI2c::readByte(bool ack) {
    uint8_t value = 0;
    sdaHigh();
    for (uint8_t i = 0; i < 8; i++) {
        delayMicroseconds(HALF_US);
        sclHigh();
        delayMicroseconds(HALF_US);
        value = (value << 1) | (digitalRead(sda) ? 1 : 0);
        sclLow();
    }
    if (ack) sdaLow(); else sdaHigh();
    delayMicroseconds(HALF_US);
    sclHigh();
    delayMicroseconds(HALF_US);
    sclLow();
    sdaHigh();
    return value;
}

// True if both lines idle high once released. An empty header also reads
// high, so callers still need an address probe to prove a device is there.
bool SoftI2c::busHasPullups() {
    busFree();
    delayMicroseconds(100);
    return digitalRead(sda) && digitalRead(scl);
}

void SoftI2c::recover() {
    busFree();
    delayMicroseconds(HALF_US);
    for (uint8_t i = 0; i < 9 && digitalRead(sda) == LOW; i++) {
        sclLow();
        delayMicroseconds(HALF_US);
        sclHigh();
        delayMicroseconds(HALF_US);
    }
    stop();
}

bool SoftI2c::probe(uint8_t addr7) {
    start();
    bool ack = writeByte(addr7 << 1);
    stop();
    return ack;
}

bool SoftI2c::write(uint8_t addr7, const uint8_t* data, size_t len) {
    start();
    bool ok = writeByte(addr7 << 1);
    for (size_t i = 0; ok && i < len; i++) ok = writeByte(data[i]);
    stop();
    return ok;
}

bool SoftI2c::read(uint8_t addr7, uint8_t* data, size_t len) {
    start();
    bool ok = writeByte((addr7 << 1) | 1);
    if (ok) {
        for (size_t i = 0; i < len; i++) data[i] = readByte(i + 1 < len);
    }
    stop();
    return ok;
}
