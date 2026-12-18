#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

// What DIO is doing with each pin it touched ("PWM", "OUT", "PULLUP"...),
// as the screens' mapping lines: "PWM GPIO 13", in GPIO order, at most 8
// (the 8th gets " ..." when there are more). The touch screen lights the
// loom wire each GPIO is on.
class DioPinRoles {
public:
    static constexpr size_t MAX_LINES = 8;

    void set(uint8_t pin, const std::string& role) { roles[pin] = role; }
    void clear(uint8_t pin) { roles.erase(pin); }
    void clearAll() { roles.clear(); }

    std::vector<std::string> lines() const {
        std::vector<std::string> out;
        for (const auto& [pin, role] : roles) {
            if (out.size() == MAX_LINES) {
                out.back() += " ...";
                break;
            }
            out.push_back(role + " GPIO " + std::to_string(pin));
        }
        return out;
    }

private:
    std::map<uint8_t, std::string> roles;
};
