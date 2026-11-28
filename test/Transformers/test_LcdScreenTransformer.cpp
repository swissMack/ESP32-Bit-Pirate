#include <unity.h>

#include "Transformers/LcdScreenTransformer.h"

namespace lcd_screen_tests {

PinoutConfig cfg(const std::string& mode, const std::vector<std::string>& mappings) {
    PinoutConfig c;
    c.setMode(mode);
    c.setMappings(mappings);
    return c;
}

void expectScreen(const char* l1, const char* l2, const LcdScreen& s) {
    TEST_ASSERT_EQUAL_STRING(l1, s[0].c_str());
    TEST_ASSERT_EQUAL_STRING(l2, s[1].c_str());
    TEST_ASSERT_EQUAL_UINT32(16, s[0].size());
    TEST_ASSERT_EQUAL_UINT32(16, s[1].size());
}

void test_connection_wifi() {
    expectScreen("Bit Pirate WiFi ", "192.168.1.42    ",
                 LcdScreenTransformer::connection(TerminalTypeEnum::WiFiClient, "192.168.1.42"));
}

void test_connection_ap() {
    auto s = LcdScreenTransformer::connection(TerminalTypeEnum::WiFiAp, "192.168.4.1");
    TEST_ASSERT_EQUAL_STRING("Bit Pirate WiFi ", s[0].c_str());
    TEST_ASSERT_EQUAL_STRING("192.168.4.1     ", s[1].c_str());
}

void test_connection_serial() {
    expectScreen("Bit Pirate USB  ", "                ",
                 LcdScreenTransformer::connection(TerminalTypeEnum::SerialPort, ""));
}

void test_connection_standalone_and_none_like_serial() {
    expectScreen("Bit Pirate USB  ", "                ",
                 LcdScreenTransformer::connection(TerminalTypeEnum::Standalone, "1.2.3.4"));
    expectScreen("Bit Pirate USB  ", "                ",
                 LcdScreenTransformer::connection(TerminalTypeEnum::None, ""));
}

void test_connection_zero_ip() {
    auto a = LcdScreenTransformer::connection(TerminalTypeEnum::WiFiClient, "0.0.0.0");
    auto b = LcdScreenTransformer::connection(TerminalTypeEnum::SerialPort, "");
    TEST_ASSERT_EQUAL_STRING(b[0].c_str(), a[0].c_str());
    TEST_ASSERT_EQUAL_STRING(b[1].c_str(), a[1].c_str());
}

void test_splash() {
    expectScreen("Bit Pirate      ", "1.8             ", LcdScreenTransformer::splash("1.8"));
}

void test_adapter() {
    expectScreen("flashrom serprog", "                ", LcdScreenTransformer::adapter("flashrom serprog"));
}

void test_adapter_truncates() {
    auto s = LcdScreenTransformer::adapter("a very long adapter name");
    TEST_ASSERT_EQUAL_STRING("a very long adap", s[0].c_str());
}

void test_i2c() {
    auto p = LcdScreenTransformer::pinPages(cfg("I2C", {"SDA GPIO 13", "SCL GPIO 12", "FREQ 100000"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("I2C   SDA  IO0  ", "GND   SCL  IO1  ", p[0]);
}

void test_onewire() {
    auto p = LcdScreenTransformer::pinPages(cfg("1WIRE", {"DATA GPIO 6"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("1WIRE DATA G6   ", "GND             ", p[0]);
}

void test_spi_four() {
    auto p = LcdScreenTransformer::pinPages(
        cfg("SPI", {"MOSI GPIO 15", "MISO GPIO 18", "CLK GPIO 16", "CS GPIO 17"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("MO IO7  MI IO4  ", "CK IO6  CS IO5  ", p[0]);
}

void test_three_pins() {
    auto p = LcdScreenTransformer::pinPages(cfg("2WIRE", {"DATA GPIO 11", "CLK GPIO 12", "RST GPIO 14"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("DI IO2  CK IO1  ", "RS G14          ", p[0]);
}

void test_abbreviations() {
    auto p = LcdScreenTransformer::pinPages(
        cfg("X", {"SCK GPIO 1", "SCLK GPIO 2", "CLOCK GPIO 3", "CSN GPIO 4",
                  "SDA GPIO 5", "SCL GPIO 6", "DATA GPIO 7", "DI GPIO 8",
                  "DO GPIO 9", "TX GPIO 10"}));
    TEST_ASSERT_EQUAL_UINT32(3, p.size());
    expectScreen("CK G1   CK G2   ", "CK G3   CS G4   ", p[0]);
    expectScreen("DA G5   CL G6   ", "DI G7   DI G8   ", p[1]);
    expectScreen("DO G9   TX IO3  ", "                ", p[2]);
}

void test_five_pins_two_pages() {
    auto p = LcdScreenTransformer::pinPages(
        cfg("JTAG", {"SCAN GPIO 1", "SCAN GPIO 2", "SCAN GPIO 3", "SCAN GPIO 4", "SCAN GPIO 5"}));
    TEST_ASSERT_EQUAL_UINT32(2, p.size());
    expectScreen("SC G5           ", "                ", p[1]);
    expectScreen("SC G1   SC G2   ", "SC G3   SC G4   ", p[0]);
}

void test_jtag_ellipsis_keeps_fourth_pin() {
    // PinoutTransformer appends " ..." to the 4th JTAG line when more pins exist.
    auto p = LcdScreenTransformer::pinPages(
        cfg("JTAG", {"SCAN GPIO 4", "SCAN GPIO 5", "SCAN GPIO 6", "SCAN GPIO 7 ..."}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("SC G4   SC G5   ", "SC G6   SC G7   ", p[0]);
}

void test_multiword_two_pins_use_last_word() {
    auto p = LcdScreenTransformer::pinPages(cfg("RFID", {"RFID SDA GPIO 15", "RFID SCL GPIO 16"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("RFID  SDA  IO7  ", "GND   SCL  IO6  ", p[0]);
}

void test_multiword_many_pins_use_last_word() {
    auto p = LcdScreenTransformer::pinPages(
        cfg("INFRARED", {"IR TX GPIO 4", "IR RX GPIO 5", "CLK GPIO 12"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    TEST_ASSERT_EQUAL_STRING("TX G4   RX G5   ", p[0][0].c_str());
}

void test_hduart_single_word_slash_name() {
    auto p = LcdScreenTransformer::pinPages(cfg("HDUART", {"RX/TX GPIO 17"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    TEST_ASSERT_EQUAL_STRING("HDUAR RX/T IO5  ", p[0][0].c_str());
}

void test_long_mode_name() {
    auto p = LcdScreenTransformer::pinPages(cfg("INFRARED", {"TX GPIO 4"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("INFRA TX   G4   ", "GND             ", p[0]);
}

void test_led_three_wire() {
    auto p = LcdScreenTransformer::pinPages(
        cfg("LED", {"DATA GPIO 15", "CLOCK GPIO 16", "LED COUNT 128", "ws2812"}));
    TEST_ASSERT_EQUAL_UINT32(1, p.size());
    expectScreen("LED   DATA IO7  ", "GND   5V        ", p[0]);
}

void test_no_pins() {
    TEST_ASSERT_TRUE(LcdScreenTransformer::pinPages(cfg("LED", {"LED COUNT 16", "apa102"})).empty());
    TEST_ASSERT_TRUE(LcdScreenTransformer::pinPages(cfg("HIZ", {})).empty());
}

}  // namespace lcd_screen_tests

void runLcdScreenTransformerTests() {
    using namespace lcd_screen_tests;
    RUN_TEST(test_connection_wifi);
    RUN_TEST(test_connection_ap);
    RUN_TEST(test_connection_serial);
    RUN_TEST(test_connection_standalone_and_none_like_serial);
    RUN_TEST(test_connection_zero_ip);
    RUN_TEST(test_splash);
    RUN_TEST(test_adapter);
    RUN_TEST(test_adapter_truncates);
    RUN_TEST(test_i2c);
    RUN_TEST(test_onewire);
    RUN_TEST(test_spi_four);
    RUN_TEST(test_three_pins);
    RUN_TEST(test_abbreviations);
    RUN_TEST(test_five_pins_two_pages);
    RUN_TEST(test_jtag_ellipsis_keeps_fourth_pin);
    RUN_TEST(test_multiword_two_pins_use_last_word);
    RUN_TEST(test_multiword_many_pins_use_last_word);
    RUN_TEST(test_hduart_single_word_slash_name);
    RUN_TEST(test_long_mode_name);
    RUN_TEST(test_led_three_wire);
    RUN_TEST(test_no_pins);
}
