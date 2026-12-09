#pragma once

#include <stddef.h>
#include <stdint.h>

// The few I2C operations a status display needs. SoftI2c implements it on
// hardware; tests use a fake.
class II2cBus {
public:
    virtual ~II2cBus() = default;
    virtual bool probe(uint8_t addr7) = 0;                                  // true = ACK
    virtual bool write(uint8_t addr7, const uint8_t* data, size_t len) = 0; // true = all ACKed
    virtual void recover() = 0;                                             // free a stuck bus
};
