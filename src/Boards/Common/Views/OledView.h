#pragma once

#include <vector>

#include "Boards/Common/Views/NoScreenDeviceView.h"
#include "Boards/Common/Views/SoftI2c.h"
#include "Boards/Common/Views/Ssd1309.h"
#include "Transformers/OledScreenTransformer.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/timers.h>

// Status OLED (2.42" SSD1309, 128x64): shows the boot splash, the connection
// (Wi-Fi IP or USB), the current mode's loom wiring (one row per wire, with
// its colour; paged every 3 s only when it does not fit), or the adapter
// name. If no display answers, every method returns immediately and the
// firmware behaves exactly as without it.
//
// All Ssd1309 access and all page state sit behind one mutex, so a mode
// change can never interleave with the paging timer and tear a screen.
class OledView : public NoScreenDeviceView {
public:
    OledView(uint8_t sda, uint8_t scl);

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
    void showScreen(const OledScreen& screen);  // caller holds the mutex
    void stopPaging();                          // caller holds the mutex

    uint8_t sda;
    uint8_t scl;
    SoftI2c bus;
    Ssd1309 oled{bus};
    bool initialized = false;   // initialize() ran once (splash shown once)
    bool ready = false;         // display found
    SemaphoreHandle_t mutex = nullptr;
    TimerHandle_t timer = nullptr;
    std::vector<OledScreen> pages;
    size_t pageIndex = 0;
};
