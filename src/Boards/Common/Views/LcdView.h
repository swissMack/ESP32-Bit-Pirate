#pragma once

#include <vector>

#include "Boards/Common/Views/Lcd1602.h"
#include "Boards/Common/Views/NoScreenDeviceView.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/timers.h>

// Status LCD: shows the boot splash, the connection (Wi-Fi IP or USB), the
// current mode with its pins (paged every 3 s when more than four), or the
// adapter name. If no backpack answers, every method returns immediately and
// the firmware behaves exactly as without the LCD.
//
// All Lcd1602 access and all page state sit behind one mutex, so a mode change
// can never interleave with the paging timer and tear a screen.
class LcdView : public NoScreenDeviceView {
public:
    LcdView(uint8_t sda, uint8_t scl);

    void initialize() override;
    void welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) override;
    void show(PinoutConfig& config) override;
    void adapterMode(const std::string& adapterName, const std::string& description,
                     const std::vector<std::string>& details) override;
    // Deliberately a no-op: keep the last screen.
    void clear() override;

private:
    static void onPageTimer(TimerHandle_t timer);
    void advancePage();
    void showScreen(const LcdScreen& screen);   // caller holds the mutex
    void stopPaging();                          // caller holds the mutex

    uint8_t sda;
    uint8_t scl;
    Lcd1602 lcd;
    bool initialized = false;   // initialize() ran once (splash shown once)
    bool ready = false;         // backpack found
    SemaphoreHandle_t mutex = nullptr;
    TimerHandle_t timer = nullptr;
    std::vector<LcdScreen> pages;
    size_t pageIndex = 0;
};
