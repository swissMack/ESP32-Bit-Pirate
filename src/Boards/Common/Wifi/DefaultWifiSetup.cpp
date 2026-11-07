#if defined(DEVICE_M5STAMPS3) || defined(DEVICE_S3DEVKIT) || defined(DEVICE_VISION_MASTER_T190) || defined(DEVICE_UMPROS3) || defined(DEVICE_CUSTOM)

#include "Boards/Common/Wifi/DefaultWifiSetup.h"
#include <Preferences.h>
#include <WiFi.h>
#include <Arduino.h>
#include <FastLED.h>

#define NVS_SSID_KEY "ssid"
#define NVS_PASS_KEY "pass"

#define NUM_LEDS 1
#if LED_TYPE_RGB
CRGB leds[NUM_LEDS];
#if defined(DEVICE_S3DEVKIT)
// The DevKit's LED is its device view (RgbLedView), written through the
// core's rgbLedWrite. FastLED here would keep the pin's RMT channel for the
// whole session, and the mode colours could no longer reach the LED.
#define WIFI_LED_BEGIN()
#define WIFI_LED_SHOW() rgbLedWrite(LED_PIN, leds[0].r, leds[0].g, leds[0].b)
#define WIFI_LED_CLEAR() rgbLedWrite(LED_PIN, 0, 0, 0)
#else
#define WIFI_LED_BEGIN() FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS)
#define WIFI_LED_SHOW() FastLED.show()
#define WIFI_LED_CLEAR() FastLED.clear(true)
#endif
#endif

Preferences& getPreferences() {
    static Preferences preferences;
    return preferences;
}

bool loadWifiCredentials(String& ssid, String& password) {
    Preferences& preferences = getPreferences();
    preferences.begin("wifi_settings", true);  // readonly = true
    ssid = preferences.getString(NVS_SSID_KEY, "");
    password = preferences.getString(NVS_PASS_KEY, "");
    preferences.end();
    return !ssid.isEmpty() && !password.isEmpty();
}

bool setupDefaultWifi() {
    #if LED_TYPE_RGB
    WIFI_LED_BEGIN();
    leds[0] = CRGB::White;
    WIFI_LED_SHOW();
    #endif

    String ssid, password;
    if (!loadWifiCredentials(ssid, password)) {
        #if LED_TYPE_RGB
        leds[0] = CRGB::Blue;
        WIFI_LED_SHOW();
        delay(2000);
        WIFI_LED_CLEAR();
        #endif
        return false;
    }

    WiFi.begin(ssid.c_str(), password.c_str());

    for (int i = 0; i < 15; ++i) {
        if (WiFi.status() == WL_CONNECTED) {
            #if LED_TYPE_RGB
            leds[0] = CRGB::Green;
            WIFI_LED_SHOW();
            delay(1000);
            WIFI_LED_CLEAR();
            #endif
            return true;
        }
        delay(1000);
    }

    #if LED_TYPE_RGB
      leds[0] = CRGB::Red;
      WIFI_LED_SHOW();
      delay(1000);
      WIFI_LED_CLEAR();
    #endif
    
    return false;
}

#endif
