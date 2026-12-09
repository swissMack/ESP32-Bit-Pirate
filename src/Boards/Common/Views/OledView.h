#pragma once

#include <vector>

#include "Boards/Common/Views/NoScreenDeviceView.h"
#include "Boards/Common/Views/SoftI2c.h"
#include "Boards/Common/Views/Ssd1309.h"
#include "Transformers/OledScreenTransformer.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <freertos/timers.h>

// Status OLED (2.42" SSD1309, 128x64): shows the boot splash, the connection
// (Wi-Fi IP or USB), the current mode's loom wiring (one row per wire, with
// its colour; paged every 3 s only when it does not fit), or the adapter
// name. With no display attached the firmware behaves as without it: callers
// only post screens, and the task's probe every 5 s is a NACK on GPIO 8/9.
//
// Drawing runs in its own low-priority task: a full screen takes about half a
// second of bit-banged I2C, and show() is called on the command path and
// inside sampling loops, so callers only post the wanted screen and return.
// The task always draws the latest posted screen, and every 5 s it re-inits
// the display and redraws everything, so a display plugged in after boot,
// replugged or browned out comes back by itself within 5 s. Only the task touches the Ssd1309 after
// initialize(); the mutex guards the page state and the wanted screen.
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
    static void drawTask(void* self);
    void drawLoop();
    void advancePage();
    void showScreen(const OledScreen& screen);  // caller holds the mutex; posts it to the task
    void stopPaging();                          // caller holds the mutex

    uint8_t sda;
    uint8_t scl;
    SoftI2c bus;
    Ssd1309 oled{bus};
    bool initialized = false;   // initialize() ran once (splash shown once)
    bool ready = false;         // display found
    SemaphoreHandle_t mutex = nullptr;
    TimerHandle_t timer = nullptr;
    TaskHandle_t task = nullptr;
    OledScreen wanted;
    std::vector<OledScreen> pages;
    size_t pageIndex = 0;
};
