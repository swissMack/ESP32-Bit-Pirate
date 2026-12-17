#pragma once

#include <string>
#include <vector>

#include "Boards/Common/Views/NoScreenDeviceView.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

// The link to the Waveshare touch screen (busPirate repo, display/): text
// lines on UART0 (Serial0; Serial1 is the UART mode, Serial2 the sniffer)
// at 115200 8N1 on two GPIOs, GPIO 8 TX / GPIO 9 RX in s3-devkit-touch.
//
// show()/welcome()/adapterMode() build the line and post it; a low-priority
// task sends it, re-sends the mode and connection with a heartbeat every
// 5 s, and reads the screen: BP1|HELLO asks for everything now, BP1|HIZ is
// posted to RemoteHizRequest for the command loop. With no screen attached
// the lines go nowhere and nothing waits on them.
class RemoteView : public NoScreenDeviceView {
public:
    RemoteView(uint8_t tx, uint8_t rx);

    void initialize() override;
    void welcome(TerminalTypeEnum& terminalType, std::string& terminalInfos) override;
    void show(PinoutConfig& config) override;
    void adapterMode(const std::string& adapterName, const std::string& description,
                     const std::vector<std::string>& details) override;
    // Deliberately a no-op: the screen keeps the last mode.
    void clear() override;

private:
    static void linkTask(void* self);
    void linkLoop();
    void post(const std::string& line);   // send now, from the caller's task
    void sendAll();                       // heartbeat, connection, mode
    void sendLine(const std::string& line);  // caller holds the mutex

    uint8_t tx;
    uint8_t rx;
    bool initialized = false;
    SemaphoreHandle_t mutex = nullptr;
    TaskHandle_t task = nullptr;
    std::string connLine;
    std::string modeLine;
};
