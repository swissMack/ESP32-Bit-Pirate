#pragma once

#include <string>
#include "Data/InputKeys.h"
#include <cstdint>

// Interface for terminal input
// This is the interface expected by the ActionDispatcher to handle user input.
// It abstracts how input is received (from keyboard, serial, web, etc.).

class IInput {
public:
    virtual ~IInput() = default;

    // Blocking read
    virtual char handler() = 0;

    // Non blocking read
    virtual char readChar() = 0;

    // Non blocking, binary-safe read: true and the byte in `out` if one was
    // waiting. Unlike readChar(), a 0x00 byte is data, not "no key".
    // Inputs without a byte stream fall back to readChar().
    virtual bool readByte(uint8_t& out) {
        const char c = readChar();
        if (c == KEY_NONE) return false;
        out = static_cast<uint8_t>(c);
        return true;
    }

    // Wait an inpout
    virtual void waitPress(uint32_t timeoutMs = 0) = 0;
    
};