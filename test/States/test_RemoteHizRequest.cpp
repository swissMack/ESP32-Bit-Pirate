#include <unity.h>

#include "States/RemoteHizRequest.h"

namespace remote_hiz_tests {

void test_a_request_is_taken_once() {
    RemoteHizRequest::take();  // start clean
    TEST_ASSERT_FALSE(RemoteHizRequest::pending());
    RemoteHizRequest::post();
    RemoteHizRequest::post();  // two taps, one HiZ
    TEST_ASSERT_TRUE(RemoteHizRequest::pending());
    TEST_ASSERT_TRUE(RemoteHizRequest::take());
    TEST_ASSERT_FALSE(RemoteHizRequest::take());
}

}  // namespace remote_hiz_tests

void runRemoteHizRequestTests() {
    using namespace remote_hiz_tests;
    RUN_TEST(test_a_request_is_taken_once);
}
