#include <unity.h>

#include "../Views/FakeI2cBus.h"
#include "Boards/Common/Views/Ssd1309.h"

namespace ssd1309_tests {

const std::vector<uint8_t> kInit = {
    0x00, 0xAE, 0xD5, 0xA0, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x20, 0x02,
    0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x7F, 0xD9, 0xF1, 0xDB, 0x34, 0xA4, 0xA6, 0xAF};

OledScreen blank() {
    OledScreen s;
    s.fill(std::string(21, ' '));
    return s;
}

// Data transfers start with the 0x40 control byte.
size_t dataWrites(const FakeI2cBus& bus) {
    size_t n = 0;
    for (const auto& w : bus.writes) if (!w.empty() && w[0] == 0x40) n++;
    return n;
}

void test_begin_probes_3c_then_3d() {
    FakeI2cBus bus;
    bus.present = {0x3D};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    TEST_ASSERT_TRUE(oled.present());
    TEST_ASSERT_EQUAL_HEX8(0x3D, oled.address());
    TEST_ASSERT_EQUAL_UINT32(2, bus.probes.size());
    TEST_ASSERT_EQUAL_HEX8(0x3C, bus.probes[0]);
}

void test_begin_absent() {
    FakeI2cBus bus;
    Ssd1309 oled(bus);
    TEST_ASSERT_FALSE(oled.begin());
    TEST_ASSERT_FALSE(oled.present());
    TEST_ASSERT_TRUE(bus.probes.size() <= 2);
    TEST_ASSERT_EQUAL_UINT32(0, bus.writes.size());
}

void test_begin_sends_init_sequence() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    TEST_ASSERT_TRUE(bus.writes.size() >= 1);
    TEST_ASSERT_EQUAL_UINT32(kInit.size(), bus.writes[0].size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(kInit.data(), bus.writes[0].data(), kInit.size());
    // and clears all 8 rows
    TEST_ASSERT_EQUAL_UINT32(8, dataWrites(bus));
}

void test_write_rows_only_changed() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    OledScreen a = blank();
    a[0] = "I2C";
    TEST_ASSERT_TRUE(oled.writeRows(a));
    OledScreen b = a;
    b[3] = "changed";
    bus.writes.clear();
    TEST_ASSERT_TRUE(oled.writeRows(b));
    TEST_ASSERT_EQUAL_UINT32(1, dataWrites(bus));
    const std::vector<uint8_t> cmd = {0x00, 0xB3, 0x00, 0x10};
    TEST_ASSERT_EQUAL_UINT32(2, bus.writes.size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(cmd.data(), bus.writes[0].data(), cmd.size());
    TEST_ASSERT_EQUAL_UINT32(129, bus.writes[1].size());
}

void test_write_rows_stops_on_nack() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    bus.nackAfter = bus.okWrites;   // everything from now on NACKs
    bus.writes.clear();
    OledScreen s = blank();
    for (auto& r : s) r = "x";
    TEST_ASSERT_FALSE(oled.writeRows(s));
    TEST_ASSERT_TRUE(bus.writes.size() <= 3);
}

// A failed write may mean the display lost power (replugged, brown-out): it
// then wakes up blank and switched off, so the next write starts with a fresh
// init and resends every row.
void test_write_rows_reinits_after_failure() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    OledScreen s = blank();
    s[0] = "x";
    TEST_ASSERT_TRUE(oled.writeRows(s));
    bus.nackAfter = bus.okWrites;
    s[1] = "y";
    TEST_ASSERT_FALSE(oled.writeRows(s));
    bus.nackAfter = 0;
    bus.writes.clear();
    TEST_ASSERT_TRUE(oled.writeRows(s));
    TEST_ASSERT_TRUE(bus.writes.size() >= 1);
    TEST_ASSERT_EQUAL_UINT32(kInit.size(), bus.writes[0].size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(kInit.data(), bus.writes[0].data(), kInit.size());
    TEST_ASSERT_EQUAL_UINT32(8, dataWrites(bus));
}

void test_write_rows_failed_reinit_returns_false() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    bus.present.clear();   // unplugged
    OledScreen s = blank();
    s[0] = "x";
    TEST_ASSERT_FALSE(oled.writeRows(s));   // fails, marks for re-init
    bus.writes.clear();
    TEST_ASSERT_FALSE(oled.writeRows(s));   // re-probe NACKs: no writes
    TEST_ASSERT_EQUAL_UINT32(0, bus.writes.size());
}

void test_write_rows_absent_is_noop() {
    FakeI2cBus bus;
    Ssd1309 oled(bus);
    oled.begin();
    bus.writes.clear();
    TEST_ASSERT_FALSE(oled.writeRows(blank()));
    TEST_ASSERT_EQUAL_UINT32(0, bus.writes.size());
}

// The periodic refresh re-sends the init sequence without "display off"
// (0xAE), so a running screen never blinks.
std::vector<uint8_t> refreshInit() {
    std::vector<uint8_t> v = kInit;
    v.erase(v.begin() + 1);   // drop 0xAE after the control byte
    return v;
}

void test_refresh_redraws_all_rows_without_blink() {
    FakeI2cBus bus;
    bus.present = {0x3C};
    Ssd1309 oled(bus);
    TEST_ASSERT_TRUE(oled.begin());
    OledScreen s = blank();
    s[0] = "I2C";
    TEST_ASSERT_TRUE(oled.writeRows(s));
    bus.writes.clear();
    TEST_ASSERT_TRUE(oled.refresh(s));
    auto init = refreshInit();
    TEST_ASSERT_EQUAL_UINT32(init.size(), bus.writes[0].size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(init.data(), bus.writes[0].data(), init.size());
    TEST_ASSERT_EQUAL_UINT32(8, dataWrites(bus));
}

// A display plugged in after boot (or after an unplug the bus could not see)
// is found and started by the next refresh.
void test_refresh_finds_late_display() {
    FakeI2cBus bus;
    Ssd1309 oled(bus);
    TEST_ASSERT_FALSE(oled.begin());
    bus.present = {0x3D};
    OledScreen s = blank();
    s[0] = "USB";
    TEST_ASSERT_TRUE(oled.refresh(s));
    TEST_ASSERT_TRUE(oled.present());
    TEST_ASSERT_EQUAL_HEX8(0x3D, oled.address());
    TEST_ASSERT_EQUAL_UINT32(8, dataWrites(bus));
}

void test_refresh_absent_sends_nothing() {
    FakeI2cBus bus;
    Ssd1309 oled(bus);
    oled.begin();
    bus.writes.clear();
    TEST_ASSERT_FALSE(oled.refresh(blank()));
    TEST_ASSERT_EQUAL_UINT32(0, bus.writes.size());
}

}  // namespace ssd1309_tests

void runSsd1309Tests() {
    using namespace ssd1309_tests;
    RUN_TEST(test_begin_probes_3c_then_3d);
    RUN_TEST(test_begin_absent);
    RUN_TEST(test_begin_sends_init_sequence);
    RUN_TEST(test_write_rows_only_changed);
    RUN_TEST(test_write_rows_stops_on_nack);
    RUN_TEST(test_write_rows_reinits_after_failure);
    RUN_TEST(test_write_rows_failed_reinit_returns_false);
    RUN_TEST(test_write_rows_absent_is_noop);
    RUN_TEST(test_refresh_redraws_all_rows_without_blink);
    RUN_TEST(test_refresh_finds_late_display);
    RUN_TEST(test_refresh_absent_sends_nothing);
}
