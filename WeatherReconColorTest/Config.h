#pragma once
// =====================================================================
//  Config.h  -  Weather Recon Color Board Test v1.0
//  by Squirrel Hunter XP
//
//  Board: ThingPulse ESP8266 WiFi Color Display Kit 2.4"
//         (Wemos D1 mini or D1 mini Pro + ILI9341 screen + XPT2046 touch)
//  Nothing in here needs to be changed. Wi-Fi and town are set up
//  from a phone, the same way as Weather Recon Color.
// =====================================================================

#define TEST_NAME    "WRC BOARD TEST"      // used by Report.h
#define TEST_VERSION "1.0"
#define APP_NAME     "Board Test"

// ---- Pins (the ThingPulse / Squix red connector board) ----
#define TFT_CS    D1
#define TFT_DC    D2
#define TFT_LED   D8      // backlight: HIGH = on, PWM = dimming
#define TOUCH_CS  D3      // touch IRQ is D4, but the touch chip is polled instead
#define BUZZER_PIN D0     // optional buzzer: + to D0, - to GND
#define SCREEN_W  240
#define SCREEN_H  320
#define SCREEN_ROTATION 2 // portrait, pin header at the top

// ---- Touch feel ----
#define HOLD_MS        400   // press and hold this long, then "LET GO!"
#define TOO_QUICK_MS   150
#define RELEASE_MS     120
#define HANDS_OFF_MS   500
#define CAL_MAGIC      0x5C1A

// ---- Board flash (EEPROM). 512 bytes so nothing of Weather Recon Color is wiped:
//   0..31   touch calibration   (shared with Weather Recon Color)
//   40..55  Weather Recon Color restart catcher (this test never touches it)
//   64..127 this test's results + stress test progress
//   128..   Wi-Fi + town setup  (shared with Weather Recon Color)
#define EEPROM_BYTES   512
#define ST_ADDR        64

// ---- Phone setup (same as Weather Recon Color) ----
#define SETUP_AP_NAME "WeatherRecon-Setup"
#define NET_UA "WeatherReconColorTest/1.0 (github.com/squirrelhunterxp)"

// ---- Screen + touch test ----
#define PASS_PX        20    // every accuracy target must land this close (pixels)
#define DRAW_SECONDS   20

// ---- Wi-Fi test ----
#define CONNECT_TIMEOUT_MS  20000
#define SIGNAL_WATCH_S      60
#define SIGNAL_EVERY_S      5
#define RADIO_OFF_S         5
#define LIGHT_SLEEP_S       30
#define DEEP_SLEEP_COUNT_S  10
#define URL_PORTAL "http://connectivitycheck.gstatic.com/generate_204"

// ---- Stress test ----
#define DROP_S          60   // part 2: Wi-Fi drop length
#define SPAM_DOWNLOADS  5    // part 3
#define RESETS_NEEDED   10   // part 4
#define RUN_UPDATES     7    // part 5: 0,5,10..30 min = 7 updates
#define RUN_EVERY_MIN   5
