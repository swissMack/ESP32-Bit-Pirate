#include <unity.h>

#include <cstring>

#include "Transformers/OledScreenTransformer.h"

namespace oled_screen_tests {

PinoutConfig cfg(const std::string& mode, const std::vector<std::string>& mappings) {
    PinoutConfig c;
    c.setMode(mode);
    c.setMappings(mappings);
    return c;
}

std::string pad(const std::string& s) {
    std::string out = s;
    out.resize(21, ' ');
    return out;
}

void expectRows(const std::vector<std::string>& rows, const OledScreen& s) {
    for (size_t i = 0; i < 8; i++) {
        TEST_ASSERT_EQUAL_UINT32(21, s[i].size());
        TEST_ASSERT_EQUAL_STRING(pad(i < rows.size() ? rows[i] : "").c_str(), s[i].c_str());
    }
}

void test_i2c_page() {
    auto p = OledScreenTransformer::pinPages(cfg("I2C", {"SDA GPIO 13", "SCL GPIO 12", "FREQ 100000"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectRows({"I2C", "IO0 orange SDA", "IO1 yellow SCL", "GND black", "VIO red"}, p[0]);
}

void test_spi_page() {
    auto p = OledScreenTransformer::pinPages(
        cfg("SPI", {"MISO GPIO 18", "CS GPIO 17", "CLK GPIO 16", "MOSI GPIO 15"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectRows({"SPI", "IO4 purple MISO", "IO5 brown  CS", "IO6 grey   CLK", "IO7 white  MOSI",
                "GND black", "VIO red"}, p[0]);
}

void test_led_page() {
    auto p = OledScreenTransformer::pinPages(
        cfg("LED", {"DATA GPIO 15", "CLOCK GPIO 16", "LED COUNT 128", "ws2812"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectRows({"LED", "IO7 white  DATA", "GND black", "5V  DevKit 5V pin"}, p[0]);
    for (const auto& row : p[0]) TEST_ASSERT_NULL(strstr(row.c_str(), "CLOCK"));
}

void test_led_without_data_is_empty() {
    TEST_ASSERT_TRUE(OledScreenTransformer::pinPages(cfg("LED", {"LED COUNT 16", "apa102"})).empty());
}

void test_off_loom_pin() {
    auto p = OledScreenTransformer::pinPages(cfg("1WIRE", {"DATA GPIO 6"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectRows({"1WIRE", "G6         DATA", "GND black", "VIO red"}, p[0]);
}

void test_multiword_name_uses_last_word() {
    auto p = OledScreenTransformer::pinPages(cfg("RFID", {"RFID SDA GPIO 15", "RFID SCL GPIO 16"}));
    expectRows({"RFID", "IO7 white  SDA", "IO6 grey   SCL", "GND black", "VIO red"}, p[0]);
}

void test_five_pins_one_page() {
    auto p = OledScreenTransformer::pinPages(cfg("JTAG", {"SCAN GPIO 13", "SCAN GPIO 12", "SCAN GPIO 11",
                                                          "SCAN GPIO 10", "SCAN GPIO 18"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    TEST_ASSERT_EQUAL_STRING(pad("VIO red").c_str(), p[0][7].c_str());
}

void test_many_pins_page() {
    auto p = OledScreenTransformer::pinPages(cfg("X", {"A GPIO 13", "B GPIO 12", "C GPIO 11", "D GPIO 10",
                                                       "E GPIO 18", "F GPIO 17", "G GPIO 16", "H GPIO 15"}));
    TEST_ASSERT_EQUAL_UINT32(2, p.size());
    TEST_ASSERT_EQUAL_STRING(pad("X 1/2").c_str(), p[0][0].c_str());
    TEST_ASSERT_EQUAL_STRING(pad("X 2/2").c_str(), p[1][0].c_str());
    int pinRows = 0, gndRows = 0;
    for (const auto& page : p) {
        for (const auto& row : page) {
            if (row.rfind("IO", 0) == 0) pinRows++;
            if (row == pad("GND black")) gndRows++;
        }
    }
    TEST_ASSERT_EQUAL_INT(8, pinRows);
    TEST_ASSERT_EQUAL_INT(1, gndRows);
}

void test_six_pins_gnd_on_extra_page() {
    auto p = OledScreenTransformer::pinPages(cfg("X", {"A GPIO 13", "B GPIO 12", "C GPIO 11",
                                                       "D GPIO 10", "E GPIO 18", "F GPIO 17"}));
    TEST_ASSERT_EQUAL_UINT32(2, p.size());
    TEST_ASSERT_EQUAL_STRING(pad("X 1/2").c_str(), p[0][0].c_str());
    expectRows({"X 2/2", "GND black", "VIO red"}, p[1]);
}

void test_no_pins_empty() {
    TEST_ASSERT_TRUE(OledScreenTransformer::pinPages(cfg("HIZ", {})).empty());
}

void test_connection_wifi() {
    expectRows({"Bit Pirate", "", "WiFi", "192.168.1.42"},
               OledScreenTransformer::connection(TerminalTypeEnum::WiFiClient, "192.168.1.42"));
    expectRows({"Bit Pirate", "", "WiFi", "192.168.4.1"},
               OledScreenTransformer::connection(TerminalTypeEnum::WiFiAp, "192.168.4.1"));
}

void test_connection_usb() {
    expectRows({"Bit Pirate", "", "USB"}, OledScreenTransformer::connection(TerminalTypeEnum::SerialPort, ""));
    expectRows({"Bit Pirate", "", "USB"}, OledScreenTransformer::connection(TerminalTypeEnum::Standalone, "1.2.3.4"));
}

void test_connection_zero_ip() {
    expectRows({"Bit Pirate", "", "USB"}, OledScreenTransformer::connection(TerminalTypeEnum::WiFiClient, "0.0.0.0"));
}

void test_splash() {
    expectRows({"Bit Pirate", "1.8"}, OledScreenTransformer::splash("1.8"));
}

void test_truncates_to_21() {
    std::string name = "abcdefghijklmnopqrstuvwxyz0123";
    expectRows({name.substr(0, 21)}, OledScreenTransformer::adapter(name));
}

void test_colours_match_table() {
    const char* const expected[][2] = {
        {"VOUT", "red"}, {"IO0", "orange"}, {"IO1", "yellow"}, {"IO2", "green"}, {"IO3", "blue"},
        {"IO4", "purple"}, {"IO5", "brown"}, {"IO6", "grey"}, {"IO7", "white"}, {"GND", "black"}};
    for (const auto& e : expected) {
        TEST_ASSERT_EQUAL_STRING(e[1], OledScreenTransformer::loomColour(e[0]).c_str());
    }
    TEST_ASSERT_EQUAL_STRING("", OledScreenTransformer::loomColour("G6").c_str());
}

}  // namespace oled_screen_tests

void runOledScreenTransformerTests() {
    using namespace oled_screen_tests;
    RUN_TEST(test_i2c_page);
    RUN_TEST(test_spi_page);
    RUN_TEST(test_led_page);
    RUN_TEST(test_led_without_data_is_empty);
    RUN_TEST(test_off_loom_pin);
    RUN_TEST(test_multiword_name_uses_last_word);
    RUN_TEST(test_five_pins_one_page);
    RUN_TEST(test_many_pins_page);
    RUN_TEST(test_six_pins_gnd_on_extra_page);
    RUN_TEST(test_no_pins_empty);
    RUN_TEST(test_connection_wifi);
    RUN_TEST(test_connection_usb);
    RUN_TEST(test_connection_zero_ip);
    RUN_TEST(test_splash);
    RUN_TEST(test_truncates_to_21);
    RUN_TEST(test_colours_match_table);
}
