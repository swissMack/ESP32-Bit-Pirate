#pragma once

#include <array>
#include <string>

// Eight text rows of the 128x64 status OLED, 21 characters each (6x8 cells).
using OledScreen = std::array<std::string, 8>;
