#pragma once

#ifdef DEVICE_S3DEVKIT

#include "Boards/Common/Views/RgbLedView.h"
#include "Boards/Common/Views/LcdView.h"
#include "Boards/Common/Views/CompositeDeviceView.h"
#include "Boards/Common/Inputs/DefaultInput.h"
#include "Boards/Common/Serial/BoardHostSerial.h"

class S3DevKitBoard final {
public:
    void initialize();
    IDeviceView& getDeviceView();
    IInput& getDeviceInput();
    IHostSerial& getHostSerial();

private:
    BoardHostSerial hostSerial;
    RgbLedView ledView{LED_PIN};
    LcdView lcdView{LCD_SDA_PIN, LCD_SCL_PIN};
    CompositeDeviceView deviceView{ledView, lcdView};
    DefaultInput deviceInput;
};

#endif
