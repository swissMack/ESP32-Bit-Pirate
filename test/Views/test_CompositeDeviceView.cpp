#include <unity.h>

#include "../Views/FakeDeviceView.h"
#include "Boards/Common/Views/CompositeDeviceView.h"

namespace composite_view_tests {

// Records the calls the composite must forward; everything else is inherited
// from FakeDeviceView.
class RecordingView final : public IDeviceView {
public:
    explicit RecordingView(uint8_t brightness) : brightnessValue(brightness) {}

    SPIClass spi;
    int initCount = 0;
    int clearCount = 0;
    std::vector<std::string> modes;
    std::vector<std::string> welcomeInfos;

    void initialize() override { initCount++; }
    SPIClass& getSharedSpiInstance() override { return spi; }
    void* getScreen() override { return nullptr; }
    void logo() override {}
    void welcome(TerminalTypeEnum&, std::string& infos) override { welcomeInfos.push_back(infos); }
    void show(PinoutConfig& config) override { modes.push_back(config.getMode()); }
    void loading() override {}
    void adapterMode(const std::string&, const std::string&, const std::vector<std::string>&) override {}
    void clear() override { clearCount++; }
    void drawLogicTrace(uint8_t, const std::vector<uint8_t>&, uint8_t) override {}
    void drawAnalogicTrace(uint8_t, const std::vector<uint8_t>&, uint8_t) override {}
    void drawWaterfall(const std::string&, float, float, const char*, int, int, int) override {}
    void setRotation(uint8_t) override {}
    void setBrightness(uint8_t b) override { brightnessValue = b; }
    uint8_t getBrightness() override { return brightnessValue; }
    void topBar(const std::string&, bool, bool) override {}
    void horizontalSelection(const std::vector<std::string>&, uint16_t, const std::string&, const std::string&) override {}

private:
    uint8_t brightnessValue;
};

void test_composite_forwards_show_to_both() {
    RecordingView a(24), b(99);
    CompositeDeviceView composite(a, b);
    PinoutConfig cfg;
    cfg.setMode("I2C");
    composite.show(cfg);
    TEST_ASSERT_EQUAL_UINT32(1, a.modes.size());
    TEST_ASSERT_EQUAL_UINT32(1, b.modes.size());
    TEST_ASSERT_EQUAL_STRING("I2C", a.modes[0].c_str());
    TEST_ASSERT_EQUAL_STRING("I2C", b.modes[0].c_str());
}

void test_composite_forwards_welcome_to_both() {
    RecordingView a(24), b(99);
    CompositeDeviceView composite(a, b);
    TerminalTypeEnum type = TerminalTypeEnum::WiFiClient;
    std::string infos = "192.168.1.42";
    composite.welcome(type, infos);
    TEST_ASSERT_EQUAL_UINT32(1, a.welcomeInfos.size());
    TEST_ASSERT_EQUAL_UINT32(1, b.welcomeInfos.size());
    TEST_ASSERT_EQUAL_STRING("192.168.1.42", b.welcomeInfos[0].c_str());
}

void test_composite_forwards_initialize_and_clear() {
    RecordingView a(24), b(99);
    CompositeDeviceView composite(a, b);
    composite.initialize();
    composite.clear();
    TEST_ASSERT_EQUAL_INT(1, a.initCount);
    TEST_ASSERT_EQUAL_INT(1, b.initCount);
    TEST_ASSERT_EQUAL_INT(1, a.clearCount);
    TEST_ASSERT_EQUAL_INT(1, b.clearCount);
}

void test_composite_brightness_from_primary() {
    RecordingView a(24), b(99);
    CompositeDeviceView composite(a, b);
    TEST_ASSERT_EQUAL_UINT8(24, composite.getBrightness());
    composite.setBrightness(7);
    TEST_ASSERT_EQUAL_UINT8(7, composite.getBrightness());
    TEST_ASSERT_EQUAL_UINT8(7, b.getBrightness());
}

}  // namespace composite_view_tests

void runCompositeDeviceViewTests() {
    using namespace composite_view_tests;
    RUN_TEST(test_composite_forwards_show_to_both);
    RUN_TEST(test_composite_forwards_welcome_to_both);
    RUN_TEST(test_composite_forwards_initialize_and_clear);
    RUN_TEST(test_composite_brightness_from_primary);
}
