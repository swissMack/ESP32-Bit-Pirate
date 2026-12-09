#pragma once

#include <set>
#include <vector>

#include "Boards/Common/Views/II2cBus.h"

// Records every write; ACKs only the addresses in `present`. Once
// `nackAfter` writes have succeeded, every later write NACKs (0 = never).
class FakeI2cBus final : public II2cBus {
public:
    std::set<uint8_t> present;
    size_t nackAfter = 0;
    std::vector<uint8_t> probes;
    std::vector<std::vector<uint8_t>> writes;   // successful and failed
    size_t okWrites = 0;
    int recovers = 0;

    bool probe(uint8_t addr7) override {
        probes.push_back(addr7);
        return present.count(addr7) > 0;
    }
    bool write(uint8_t addr7, const uint8_t* data, size_t len) override {
        writes.emplace_back(data, data + len);
        if (!present.count(addr7)) return false;
        if (nackAfter && okWrites >= nackAfter) return false;
        okWrites++;
        return true;
    }
    void recover() override { recovers++; }
};
