#include <unity.h>

#include "Boards/Common/Views/Font5x7.h"
#include "Boards/Common/Views/OledFrame.h"

namespace oled_frame_tests {

void test_render_space_is_blank() {
    auto row = OledFrame::renderRow(" ");
    for (uint8_t b : row) TEST_ASSERT_EQUAL_UINT8(0, b);
}

void test_render_A_matches_font() {
    auto row = OledFrame::renderRow("A");
    for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_UINT8(FONT5X7['A' - 0x20][i], row[i]);
    TEST_ASSERT_EQUAL_UINT8(0, row[5]);
    // 'A' is not blank
    TEST_ASSERT_NOT_EQUAL(0, row[0] | row[1] | row[2] | row[3] | row[4]);
}

void test_render_cuts_at_21() {
    auto row = OledFrame::renderRow(std::string(30, 'A'));
    for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_UINT8(FONT5X7['A' - 0x20][i], row[120 + i]);
    TEST_ASSERT_EQUAL_UINT8(0, row[125]);
    TEST_ASSERT_EQUAL_UINT8(0, row[126]);
    TEST_ASSERT_EQUAL_UINT8(0, row[127]);
}

void test_font_unknown_char() {
    auto a = OledFrame::renderRow("\xC3");
    auto b = OledFrame::renderRow("?");
    TEST_ASSERT_EQUAL_UINT8_ARRAY(b.data(), a.data(), 128);
}

}  // namespace oled_frame_tests

void runOledFrameTests() {
    using namespace oled_frame_tests;
    RUN_TEST(test_render_space_is_blank);
    RUN_TEST(test_render_A_matches_font);
    RUN_TEST(test_render_cuts_at_21);
    RUN_TEST(test_font_unknown_char);
}
