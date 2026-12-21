# Weather Recon Color Board Test v1.0

Checks every part of a **ThingPulse ESP8266 WiFi Color Display Kit 2.4"** (Wemos D1 mini or D1 mini Pro, ILI9341 screen, XPT2046 touch), before or after you put [Weather Recon Color](https://github.com/squirrelhunterxp/Weather-Recon-Color) on it.

One program, one upload. Tap a test on the menu. Every result shows on the screen and goes to the Arduino Serial Monitor, ready to paste into a bug report.

## On the real board

All 18 checks passed on the author's kit (D1 mini Pro), 21 Dec 2026.

| | | | | |
|---|---|---|---|---|
| <img src="images/photo-01-calibrate.jpg" width="150"><br>Touch calibration | <img src="images/photo-02-weather.jpg" width="150"><br>Weather step | <img src="images/photo-03-signal-watch.jpg" width="150"><br>Signal watch | <img src="images/photo-04-stress-30-min-run.jpg" width="150"><br>Stress: 30-min run | <img src="images/photo-05-results-all-pass.jpg" width="150"><br>Results |

## The tests

| Menu button | What it checks | Time |
|---|---|---|
| **1 SCREEN + TOUCH** | 6 color screens (dead dots, lines), backlight dimming, touch calibration (4 corners), touch accuracy (5 targets), free draw (weak spots), optional buzzer on D0 | ~4 min |
| **2 WI-FI + WEATHER** | finds your Wi-Fi, joins it, internet + time, downloads your weather, US weather alerts, signal watch, radio off/on, light sleep, deep sleep (the RESET button wakes it) | ~4 min |
| **3 STRESS** (optional) | unplug during a download, Wi-Fi drop, screen spam during downloads, 10 RESET presses, 30-minute run with a memory-leak check | ~45 min |
| **RESULTS** | every test you ran, PASS / FAIL / SKIP | |

- **The first time**, the SCREEN + TOUCH test starts by itself. It sets up the touch screen.
- **Wi-Fi and town** are set up from your phone: the board shows 2 QR codes (join the board's Wi-Fi **WeatherRecon-Setup**, then open the setup page at **192.168.4.1**). No code to edit.
- **Saved in the same place as Weather Recon Color.** Set up once in either program and the other starts already set up. The test never wipes the Weather Recon Color settings.
- Results are kept through unplugging, RESET and deep sleep. The stress test picks up where it left off.

## How to press

- **On the menu:** a quick tap.
- **During a test:** press and **hold** until it says **LET GO**, then lift. A fingernail works best.
- **The RESET button** is the small button on the side of the Wemos board, next to the USB plug. The deep sleep step and stress part 4 use it.

## Put it on the board (Arduino IDE)

1. **File > Preferences > Additional boards manager URLs:**
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
2. **Boards Manager:** install **esp8266** (3.1.x).
3. **Library Manager:** install **Adafruit GFX Library**, **Adafruit ILI9341**, **XPT2046_Touchscreen** (Paul Stoffregen), **ArduinoJson** (v7).
4. Open `WeatherReconColorTest/WeatherReconColorTest.ino`.
5. **Tools > Board:** **LOLIN(WEMOS) D1 mini Pro** (kit with a D1 mini Pro) or **LOLIN(WEMOS) D1 R2 & mini** (kit with a plain D1 mini).
6. **Tools > Erase Flash: Only Sketch** (so your settings stay).
7. **Tools > Port:** the board's port. Click **Upload**.
8. Optional: **Tools > Serial Monitor**, 115200 baud, to watch the full report.

When you're done testing, upload Weather Recon Color the same way. It finds your Wi-Fi, town and touch setup already saved.

## Reading the results

| Result | Means |
|---|---|
| **PASS** | that part works |
| **FAIL** | that part didn't work. The Serial Monitor says why |
| **SKIP** | skipped on purpose (no buzzer, NWS alerts outside the US, a stress part you skipped) |
| **--** | not run yet |

**Common fixes**

| Problem | Try this |
|---|---|
| Touch lands in the wrong place | Run 1 SCREEN + TOUCH again. Press harder, hold until LET GO |
| Wi-Fi not found | The board only sees **2.4 GHz** Wi-Fi, not 5 GHz. The Serial Monitor lists every network it can see |
| Connect fails | Wrong password: menu > CHANGE WI-FI / TOWN |
| Internet BLOCKED | Hotel or cafe Wi-Fi with a sign-in page. Use a home network or a phone hotspot |
| NWS alerts SKIP | Normal outside the US: the alerts come from the US National Weather Service |

## Privacy

Your Wi-Fi name, password and town stay on the board. Weather comes from [Open-Meteo](https://open-meteo.com) (free, no account), town lookup from Open-Meteo and [Zippopotam.us](https://zippopotam.us), US alerts from the [National Weather Service](https://www.weather.gov). Nothing is sent anywhere else.

## License

MIT (see `LICENSE`). Libraries and services: `THIRD-PARTY.md`.

Made by **Squirrel Hunter XP**.
