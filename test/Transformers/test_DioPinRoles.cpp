#include <unity.h>

#include "Transformers/DioPinRoles.h"

namespace dio_pin_roles_tests {

void test_no_roles_no_lines() {
    DioPinRoles r;
    TEST_ASSERT_EQUAL(0, r.lines().size());
}

void test_lines_in_gpio_order_in_the_screens_format() {
    DioPinRoles r;
    r.set(13, "PWM");
    r.set(12, "OUT");
    r.set(10, "PULLUP");
    const auto l = r.lines();
    TEST_ASSERT_EQUAL(3, l.size());
    TEST_ASSERT_EQUAL_STRING("PULLUP GPIO 10", l[0].c_str());
    TEST_ASSERT_EQUAL_STRING("OUT GPIO 12", l[1].c_str());
    TEST_ASSERT_EQUAL_STRING("PWM GPIO 13", l[2].c_str());
}

void test_a_new_role_replaces_the_old_and_clear_removes() {
    DioPinRoles r;
    r.set(13, "PWM");
    r.set(13, "IN");
    r.set(12, "OUT");
    r.clear(12);
    const auto l = r.lines();
    TEST_ASSERT_EQUAL(1, l.size());
    TEST_ASSERT_EQUAL_STRING("IN GPIO 13", l[0].c_str());
    r.clearAll();
    TEST_ASSERT_EQUAL(0, r.lines().size());
}

void test_at_most_eight_lines_then_dots() {
    DioPinRoles r;
    for (uint8_t p = 1; p <= 10; ++p) r.set(p, "OUT");
    const auto l = r.lines();
    TEST_ASSERT_EQUAL(8, l.size());
    TEST_ASSERT_EQUAL_STRING("OUT GPIO 8 ...", l[7].c_str());
}

}  // namespace dio_pin_roles_tests

void runDioPinRolesTests() {
    using namespace dio_pin_roles_tests;
    RUN_TEST(test_no_roles_no_lines);
    RUN_TEST(test_lines_in_gpio_order_in_the_screens_format);
    RUN_TEST(test_a_new_role_replaces_the_old_and_clear_removes);
    RUN_TEST(test_at_most_eight_lines_then_dots);
}
