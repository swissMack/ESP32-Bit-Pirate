#pragma once

#ifdef DEVICE_S3DEVKIT

#include "Boards/Common/Views/RgbLedView.h"
#include "Boards/Common/Views/OledView.h"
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
#ifdef OLED_SDA_PIN
    // Status OLED on its own two GPIOs; boards without the flags keep the
    // plain LED view.
    OledView oledView{OLED_SDA_PIN, OLED_SCL_PIN};
    CompositeDeviceView deviceView{ledView, oledView};
#else
    RgbLedView& deviceView = ledView;
#endif
    DefaultInput deviceInput;
};

#endif
