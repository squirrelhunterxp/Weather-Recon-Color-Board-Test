// =====================================================================
//  WeatherReconColorTest.ino  -  Weather Recon Color Board Test v1.0
//  by Squirrel Hunter XP
//
//  Checks every part of a ThingPulse ESP8266 WiFi Color Display Kit 2.4"
//  before (or after) you put Weather Recon Color on it.
//
//  Board setting:  LOLIN(WEMOS) D1 mini Pro   (kit with a D1 mini Pro)
//                  LOLIN(WEMOS) D1 R2 & mini  (kit with a plain D1 mini)
//  Libraries: Adafruit GFX Library, Adafruit ILI9341, XPT2046_Touchscreen,
//             ArduinoJson (v7)
//
//  MENU (tap a button):
//   1 SCREEN + TOUCH   colors, backlight, touch calibration + accuracy,
//                      free draw, buzzer on D0 (optional)        ~4 min
//   2 WI-FI + WEATHER  find + join your Wi-Fi, internet + time, weather,
//                      US weather alerts, signal, radio off/on,
//                      light sleep, deep sleep (RESET wakes it)  ~4 min
//   3 STRESS           unplug, Wi-Fi drop, screen spam, 10 RESETs,
//                      30-minute run (optional)                 ~45 min
//   RESULTS            everything you ran, also sent to the Serial Monitor
//
//  The first time, the SCREEN + TOUCH test runs by itself (it sets up touch).
//  Wi-Fi and town are set up from a phone (QR codes on the screen), the same
//  way as Weather Recon Color, and saved in the same place: set up once and
//  Weather Recon Color starts already set up.
//  Everything also goes to the USB port (Serial Monitor, 115200 baud).
// =====================================================================

#include <SPI.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <time.h>
#include <stdarg.h>
#include <stddef.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>

#include "Config.h"

Adafruit_ILI9341 tft(TFT_CS, TFT_DC);
XPT2046_Touchscreen ts(TOUCH_CS);

#include "Report.h"
#include "Screen.h"
#include "Touch.h"
#include "Helpers.h"
#include "Settings.h"
#include "State.h"
#include "QRCodes.h"
#include "Setup.h"
#include "Net.h"
#include "TestScreen.h"
#include "TestWiFi.h"
#include "TestStress.h"
#include "Menu.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  pinMode(TFT_LED, OUTPUT);
  digitalWrite(TFT_LED, HIGH);
  analogWriteRange(255);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  EEPROM.begin(EEPROM_BYTES);
  tft.begin();
  tft.setRotation(SCREEN_ROTATION);
  ts.begin();
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  reportBoard();
  loadCal();
  loadCfg();
  loadSt();
  repf("Setup: %s  Wi-Fi \"%s\"  town \"%s\"", cfg.ok ? "yes" : "no", cfg.ssid, cfg.town);
  uint8_t next = rtcNextTake();

  // 1. Woke from the Wi-Fi test's deep sleep step
  if (st.run == RUN_WIFI_DEEP) { stepDeepWoke(); afterTest(); }
  // 2. Restarted in the middle of the stress test (unplug, RESET presses...)
  else if (st.run == RUN_STRESS) { if (runStressTest(true)) afterTest(); }
  // 3. Just finished the phone setup: go straight into the test it was for
  else if (next == NEXT_WIFI && cfg.ok)   { if (runWiFiTest(true)) afterTest(); }
  else if (next == NEXT_STRESS && cfg.ok) { if (runStressTest()) afterTest(); }
  // 4. Never set up touch: the screen + touch test goes first
  else if (!calOk) { runScreenTest(); afterTest(); }

  runMenu();                      // never returns
}

void loop() {}
