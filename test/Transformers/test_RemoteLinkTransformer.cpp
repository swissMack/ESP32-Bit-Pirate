#include <unity.h>

#include "Transformers/RemoteLinkTransformer.h"

namespace remote_link_tests {

PinoutConfig cfg(const std::string& mode, const std::vector<std::string>& mappings) {
    PinoutConfig c;
    c.setMode(mode);
    c.setMappings(mappings);
    return c;
}

// The same string as busPirate's tests/test_display_sim.py (mode_line("I2C")):
// the touch screen must read exactly what this firmware sends.
const char* I2C_FIXTURE = "BP1|MODE|I2C|SDA GPIO 13|SCL GPIO 12";

void test_mode_line_matches_the_display_fixture() {
    TEST_ASSERT_EQUAL_STRING(I2C_FIXTURE,
        RemoteLinkTransformer::mode(cfg("I2C", {"SDA GPIO 13", "SCL GPIO 12"})).c_str());
}

void test_hiz_has_no_pins() {
    TEST_ASSERT_EQUAL_STRING("BP1|MODE|HIZ", RemoteLinkTransformer::mode(cfg("HIZ", {})).c_str());
}

void test_a_long_mode_line_keeps_whole_mappings_within_200() {
    std::vector<std::string> many;
    for (int i = 0; i < 40; ++i) many.push_back("SCAN GPIO " + std::to_string(10 + i));
    const std::string line = RemoteLinkTransformer::mode(cfg("JTAG", many));
    TEST_ASSERT_TRUE(line.size() <= RemoteLinkTransformer::MAX_LINE);
    TEST_ASSERT_EQUAL_STRING("BP1|MODE|JTAG|SCAN GPIO 10|", line.substr(0, 27).c_str());
    const size_t last = line.rfind('|');
    TEST_ASSERT_EQUAL_STRING("SCAN GPIO ", line.substr(last + 1, 10).c_str());  // whole mapping
    TEST_ASSERT_EQUAL(std::string::npos, line.find('\n'));
}

void test_conn_lines() {
    TEST_ASSERT_EQUAL_STRING("BP1|CONN|USB",
        RemoteLinkTransformer::conn(TerminalTypeEnum::SerialPort, "").c_str());
    TEST_ASSERT_EQUAL_STRING("BP1|CONN|WIFI|192.168.1.50",
        RemoteLinkTransformer::conn(TerminalTypeEnum::WiFiClient, "192.168.1.50").c_str());
    TEST_ASSERT_EQUAL_STRING("BP1|CONN|WIFI|192.168.4.1",
        RemoteLinkTransformer::conn(TerminalTypeEnum::WiFiAp, "192.168.4.1").c_str());
}

void test_adapter_line_cleans_separators() {
    TEST_ASSERT_EQUAL_STRING("BP1|ADAPTER|Flash|SPI/NOR|25Q32",
        RemoteLinkTransformer::adapter("Flash", "SPI|NOR", {"25Q32\r\n"}).c_str());
}

void test_heartbeat() {
    TEST_ASSERT_EQUAL_STRING("BP1|HB", RemoteLinkTransformer::heartbeat().c_str());
}

void test_parse_requests_from_the_screen() {
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("BP1|HIZ") == RemoteRequest::Hiz);
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("BP1|HIZ\r") == RemoteRequest::Hiz);
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("BP1|HELLO") == RemoteRequest::Hello);
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("junk") == RemoteRequest::None);
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("BP1|HIZX") == RemoteRequest::None);
    TEST_ASSERT_TRUE(RemoteLinkTransformer::parse("ESP-ROM:esp32s3-20210327") == RemoteRequest::None);
}

}  // namespace remote_link_tests

void runRemoteLinkTransformerTests() {
    using namespace remote_link_tests;
    RUN_TEST(test_mode_line_matches_the_display_fixture);
    RUN_TEST(test_hiz_has_no_pins);
    RUN_TEST(test_a_long_mode_line_keeps_whole_mappings_within_200);
    RUN_TEST(test_conn_lines);
    RUN_TEST(test_adapter_line_cleans_separators);
    RUN_TEST(test_heartbeat);
    RUN_TEST(test_parse_requests_from_the_screen);
}
