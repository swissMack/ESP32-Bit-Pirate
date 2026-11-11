#pragma once

#include "Interfaces/IDeviceView.h"

// Drives two views as one: every call goes to the primary, then to the
// secondary. Anything that returns a value (SPI, screen, brightness) comes
// from the primary. Used to put the RGB mode LED and the status LCD side by
// side on the S3 DevKit.
class CompositeDeviceView : public IDeviceView {
public:
    CompositeDeviceView(IDeviceView& primary, IDeviceView& secondary)
        : first(primary), second(secondary) {}

    void initialize() override { first.initialize(); second.initialize(); }
    SPIClass& getSharedSpiInstance() override { return first.getSharedSpiInstance(); }
    void* getScreen() override { return first.getScreen(); }
    void logo() override { first.logo(); second.logo(); }
    void welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) override {
        first.welcome(terminalType, terminalInfos);
        second.welcome(terminalType, terminalInfos);
    }
    void show(PinoutConfig& config) override { first.show(config); second.show(config); }
    void loading() override { first.loading(); second.loading(); }
    void adapterMode(const std::string& adapterName, const std::string& description,
                     const std::vector<std::string>& details) override {
        first.adapterMode(adapterName, description, details);
        second.adapterMode(adapterName, description, details);
    }
    void clear() override { first.clear(); second.clear(); }
    void drawLogicTrace(uint8_t pin, const std::vector<uint8_t>& buffer, uint8_t step) override {
        first.drawLogicTrace(pin, buffer, step);
        second.drawLogicTrace(pin, buffer, step);
    }
    void drawAnalogicTrace(uint8_t pin, const std::vector<uint8_t>& buffer, uint8_t step) override {
        first.drawAnalogicTrace(pin, buffer, step);
        second.drawAnalogicTrace(pin, buffer, step);
    }
    void drawWaterfall(const std::string& title, float startValue, float endValue, const char* unit,
                       int rowIndex, int rowCount, int level) override {
        first.drawWaterfall(title, startValue, endValue, unit, rowIndex, rowCount, level);
        second.drawWaterfall(title, startValue, endValue, unit, rowIndex, rowCount, level);
    }
    void setRotation(uint8_t rotation) override { first.setRotation(rotation); second.setRotation(rotation); }
    void setBrightness(uint8_t brightness) override { first.setBrightness(brightness); second.setBrightness(brightness); }
    uint8_t getBrightness() override { return first.getBrightness(); }
    void topBar(const std::string& title, bool submenu, bool searchBar) override {
        first.topBar(title, submenu, searchBar);
        second.topBar(title, submenu, searchBar);
    }
    void horizontalSelection(const std::vector<std::string>& options, uint16_t selectedIndex,
                             const std::string& description1, const std::string& description2) override {
        first.horizontalSelection(options, selectedIndex, description1, description2);
        second.horizontalSelection(options, selectedIndex, description1, description2);
    }

private:
    IDeviceView& first;
    IDeviceView& second;
};
