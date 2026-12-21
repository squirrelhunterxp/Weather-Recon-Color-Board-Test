#pragma once
// =====================================================================
//  TestWiFi.h  -  TEST 2: WI-FI + WEATHER  (about 4 minutes)
//   1 Find your network      2 Connect             3 Internet + time
//   4 Weather (Open-Meteo)   5 NWS alerts (US)     6 Signal watch 60 s
//   7 Radio OFF -> ON        8 Light sleep         9 Deep sleep -> RESET wakes it
//  Uses the Wi-Fi + town from the phone setup.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

const char* const wifiName[WIFI_N] = {
  "Find network", "Connect", "Internet+time", "Weather", "NWS alerts",
  "Signal watch", "Radio off/on", "Light sleep", "Deep sleep"};

// ---------- page helpers ----------
int lineY = 0;
void wPage(int step, const char* title) {
  tft.fillScreen(C_BLACK);
  char h[24];
  snprintf(h, sizeof(h), "STEP %d of %d", step, WIFI_N);
  header(h);
  centerText(title, 30, 2, C_YELLOW, C_BLACK);
  lineY = 56;
}
void line2(const char* s, uint16_t c = C_WHITE) { centerText(s, lineY, fitSize(s), c, C_BLACK); lineY += 22; }
void line1(const char* s, uint16_t c = C_WHITE) { centerText(s, lineY, 1, c, C_BLACK); lineY += 13; }
void linef(uint16_t c, const char* fmt, ...) {
  char b[48]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
  line2(b, c);
}
void wResultR(int i, uint8_t r, long v) {
  st.wifi[i] = r;
  st.wifiVal[i] = (int16_t)constrain(v, -32768L, 32767L);
  saveSt();
  bandWord(resWord(r), r == R_PASS ? C_BLACK : C_WHITE, r == R_PASS ? C_GREEN : r == R_FAIL ? C_RED : C_DKGRAY);
  repf("STEP %d %s : %s  (%ld)", i + 1, wifiName[i], resWord(r), v);
  delay(1500);
}
void wResult(int i, bool ok, long v) { wResultR(i, ok ? R_PASS : R_FAIL, v); }

int bars(int rssi) {
  if (rssi >= -55) return 4; if (rssi >= -65) return 3;
  if (rssi >= -75) return 2; if (rssi >= -85) return 1; return 0;
}
void drawBars(int x, int y, int n) {
  for (int i = 0; i < 4; i++) {
    int h = 8 + i * 8;
    tft.fillRect(x + i * 14, y + 32 - h, 10, h, i < n ? C_GREEN : C_DKGRAY);
  }
}

// ---------- 1. Find network ----------
bool stepFind() {
  wPage(1, "FIND NETWORK");
  line1("Looking for your Wi-Fi:");
  line2(cfg.ssid, C_WHITE);
  repf("STEP 1  Scan for \"%s\"", cfg.ssid);
  WiFi.persistent(false);
  WiFi.forceSleepWake();
  delay(1);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  for (int tryN = 1; tryN <= 3; tryN++) {
    int n = WiFi.scanNetworks();
    repf("  Scan %d of 3: %d networks", tryN, n);
    int best = -1, bestRssi = -999;
    for (int i = 0; i < n; i++) {
      repf("    %3d dBm  ch %2d  %s%s", WiFi.RSSI(i), WiFi.channel(i), WiFi.SSID(i).c_str(),
           WiFi.encryptionType(i) == ENC_TYPE_NONE ? "  (open)" : "");
      if (WiFi.SSID(i) == cfg.ssid && WiFi.RSSI(i) > bestRssi) { best = i; bestRssi = WiFi.RSSI(i); }
    }
    if (best >= 0) {
      bool open = WiFi.encryptionType(best) == ENC_TYPE_NONE;
      int ch = WiFi.channel(best);
      line2("FOUND", C_GREEN);
      drawBars(92, lineY + 4, bars(bestRssi));
      lineY += 44;
      linef(C_WHITE, "%d dBm  %d of 4 bars", bestRssi, bars(bestRssi));
      char b[40]; snprintf(b, sizeof(b), "channel %d, %s", ch, open ? "open (no password)" : "has a password");
      line1(b, C_GRAY);
      if (open && cfg.pass[0]) line1("Open network: the password is ignored.", C_GRAY);
      if (!open && !cfg.pass[0]) line1("It wants a password. Setup has none!", C_ORANGE);
      WiFi.scanDelete();
      wResult(0, true, bestRssi);
      return true;
    }
    WiFi.scanDelete();
    linef(C_ORANGE, "Not found (try %d of 3)", tryN);
    delay(800);
  }
  line1("The board only sees 2.4 GHz Wi-Fi.", C_ORANGE);
  line1("Networks it CAN see: Serial Monitor.", C_ORANGE);
  wResult(0, false, 0);
  return false;
}

// ---------- 2. Connect ----------
bool stepConnect() {
  wPage(2, "CONNECT");
  line1(cfg.ssid);
  rep("STEP 2  Connect");
  long ms = joinWiFi(false, true);
  if (ms < 0) {
    line2("NO CONNECT", C_RED);
    line1(whyFail(WiFi.status()), C_ORANGE);
    line1("Check the password: CHANGE WI-FI", C_ORANGE);
    line1("on the menu.", C_ORANGE);
    wResult(1, false, -1);
    return false;
  }
  linef(C_GREEN, "Joined in %.1f s", ms / 1000.0f);
  line1(WiFi.localIP().toString().c_str());
  wResult(1, true, ms);
  return true;
}

// ---------- 3. Internet + time ----------
bool stepInternet() {
  wPage(3, "INTERNET + TIME");
  rep("STEP 3  Internet check + time");
  WiFiClient c;
  HTTPClient http;
  int code = -1;
  if (http.begin(c, URL_PORTAL)) { code = http.GET(); http.end(); }
  repf("  Internet check answered %d (204 = clear road)", code);
  bool portal = (code != 204);
  if (portal) {
    line2("BLOCKED", C_RED);
    line1("A hotel/cafe sign-in page, or", C_ORANGE);
    line1("no internet behind the Wi-Fi.", C_ORANGE);
    linef(C_ORANGE, "answer %d", code);
  } else line2("Internet OK", C_GREEN);
  configTime(cfg.tz, "pool.ntp.org", "time.nist.gov");
  uint32_t t0 = millis();
  time_t now = time(nullptr);
  while (now < 1700000000 && millis() - t0 < 15000) { delay(200); now = time(nullptr); }
  bool timeOk = now >= 1700000000;
  if (timeOk) {
    struct tm* lt = localtime(&now);
    char b[24];
    strftime(b, sizeof(b), cfg.h24 ? "%H%M  %a %d %b" : "%I:%M%p  %a %d %b", lt);
    line2(b, C_WHITE);
    char t[48]; snprintf(t, sizeof(t), "%s time", cfg.town);
    line1(t, C_GRAY);
    repf("  Time: %s (%s, took %lu ms)", b, cfg.tz, (unsigned long)(millis() - t0));
  } else { line2("No time", C_RED); rep("  Time server did not answer"); }
  wResult(2, !portal && timeOk, code);
  return !portal;
}

// ---------- 4. Weather ----------
bool stepWeather() {
  wPage(4, "WEATHER");
  char t[48]; snprintf(t, sizeof(t), "%s  (Open-Meteo)", cfg.town);
  line1(t);
  rep("STEP 4  Weather from Open-Meteo");
  bool ok = getWeather();
  if (ok) {
    lineY += 6;
    char b[24];
    snprintf(b, sizeof(b), "%d %s", (int)lroundf(wxTemp), tUnit());
    centerText(b, lineY, 4, C_WHITE, C_BLACK); lineY += 38;
    line2(wxText(wxCode), C_YELLOW);
    linef(C_WHITE, "Humidity %d%%", (int)lroundf(wxHum));
    linef(C_WHITE, "Wind %d  Gust %d %s", (int)lroundf(wxWind), (int)lroundf(wxGust), wUnit());
    repf("  %.1f %s, %s (code %d), RH %.0f%%, wind %.0f, gust %.0f %s",
         wxTemp, tUnit(), wxText(wxCode), wxCode, wxHum, wxWind, wxGust, wUnit());
  } else line2("NO WEATHER", C_RED);
  wResult(3, ok, ok ? lroundf(wxTemp * 10) : 0);
  delay(2500);
  return ok;
}

// ---------- 5. NWS alerts (US only) ----------
bool stepAlerts() {
  wPage(5, "NWS ALERTS");
  rep("STEP 5  National Weather Service alerts");
  if (!isUS()) {
    line1("Weather alerts come from the US");
    line1("National Weather Service,");
    line1("so this step is US only.");
    wResultR(4, R_SKIP, 0);
    return true;
  }
  line1("National Weather Service");
  char url[110];
  snprintf(url, sizeof(url), "https://api.weather.gov/alerts/active?point=%.4f,%.4f", cfg.lat, cfg.lon);
  BearSSL::WiFiClientSecure sc;
  sc.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(10000);
  bool ok = false;
  int count = 0;
  char first[40] = "";
  if (http.begin(sc, url)) {
    http.setUserAgent(NET_UA);
    http.addHeader("Accept", "application/geo+json");
    int code = http.GET();
    repf("  NWS answered %d  (free RAM %u)", code, ESP.getFreeHeap());
    if (code == 200) {
      Stream& s = http.getStream();
      while (s.find("\"event\": \"")) {
        count++;
        if (count == 1) { size_t n = s.readBytesUntil('"', first, sizeof(first) - 1); first[n] = 0; }
        if (count > 20) break;
      }
      ok = true;
    }
    http.end();
  }
  if (ok) {
    lineY += 10;
    if (count == 0) line2("NO ALERTS", C_GREEN);
    else { linef(C_ORANGE, "%d ALERT%s", count, count == 1 ? "" : "S"); line1(first, C_YELLOW); }
    repf("  Active alerts: %d  first: %s", count, first);
  } else line2("COULDN'T CHECK", C_RED);
  wResult(4, ok, count);
  return ok;
}

// ---------- 6. Signal watch ----------
bool stepSignal() {
  wPage(6, "SIGNAL WATCH");
  line1("60 s. Move it around as far as");
  line1("the cable reaches, or leave it.");
  line1("Either way is fine.");
  rep("STEP 6  Signal watch 60 s");
  int lo = 0, hi = -200, drops = 0;
  int topY = lineY + 6;
  for (int s = 0; s <= SIGNAL_WATCH_S; s += SIGNAL_EVERY_S) {
    bool on = WiFi.status() == WL_CONNECTED;
    int r = on ? WiFi.RSSI() : -100;
    if (!on) drops++;
    if (r < lo || lo == 0) lo = r;
    if (r > hi) hi = r;
    tft.fillRect(0, topY, SCREEN_W, 60, C_BLACK);
    drawBars(92, topY, bars(r));
    char b[32];
    snprintf(b, sizeof(b), "%d dBm   %d s left", r, SIGNAL_WATCH_S - s);
    centerText(b, topY + 40, 2, C_WHITE, C_BLACK);
    int gx = 18 + (s / SIGNAL_EVERY_S) * 16;
    int gh = constrain(r + 100, 0, 70);
    tft.fillRect(gx, 250 - gh, 12, gh, bars(r) >= 2 ? C_GREEN : C_ORANGE);
    repf("  %2d s  %d dBm  %d bars%s", s, r, bars(r), on ? "" : "  DROPPED");
    if (s < SIGNAL_WATCH_S) delay(SIGNAL_EVERY_S * 1000);
  }
  tft.drawFastHLine(10, 251, 220, C_GRAY);
  centerText("signal over the minute", 256, 1, C_GRAY, C_BLACK);
  repf("  Weakest %d dBm, strongest %d dBm, drops %d", lo, hi, drops);
  wResult(5, drops == 0, lo);
  return drops == 0;
}

// ---------- 7. Radio OFF -> ON ----------
bool stepRadio() {
  wPage(7, "RADIO OFF / ON");
  line1("Wi-Fi radio goes fully OFF for 5 s,");
  line1("then back ON and reconnects.");
  line1("(This board has no Bluetooth.)", C_GRAY);
  rep("STEP 7  Radio OFF -> ON");
  radioOff();
  bandWord("RADIO OFF", C_WHITE, C_RED);
  delay(RADIO_OFF_S * 1000);
  WiFi.forceSleepWake();
  delay(1);
  bandWord("RADIO ON", C_BLACK, C_GREEN);
  delay(600);
  bandClear();
  long ms = joinWiFi(false, true);
  if (ms >= 0) linef(C_GREEN, "Back in %.1f s", ms / 1000.0f);
  else line2("NO RECONNECT", C_RED);
  wResult(6, ms >= 0, ms);
  return ms >= 0;
}

// ---------- 8. Light sleep ----------
void screenSleep(bool on) {
  if (on) { digitalWrite(TFT_LED, LOW); tft.sendCommand(ILI9341_SLPIN); }
  else { tft.sendCommand(ILI9341_SLPOUT); delay(120); digitalWrite(TFT_LED, HIGH); }
}

bool stepLight() {
  wPage(8, "LIGHT SLEEP");
  line1("Screen + radio go to sleep.");
  line1("Screen goes DARK. That's normal.", C_YELLOW);
  line2("To wake it:", C_WHITE);
  line1("TOUCH the screen, or wait 30 s.");
  rep("STEP 8  Light sleep (screen + radio off)");
  for (int s = 5; s > 0; s--) { char b[24]; snprintf(b, sizeof(b), "sleeping in %d", s); footer(b); delay(1000); }
  waitRelease();
  radioOff();
  screenSleep(true);
  uint32_t t0 = millis();
  bool touched = false;
  while (millis() - t0 < LIGHT_SLEEP_S * 1000UL) { if (isTouched()) { touched = true; break; } delay(50); }
  uint32_t slept = millis() - t0;
  screenSleep(false);
  WiFi.forceSleepWake();
  delay(1);
  repf("  Awake after %lu ms (%s)", (unsigned long)slept, touched ? "touch" : "timer");
  wPage(8, "LIGHT SLEEP");
  linef(C_GREEN, "AWAKE (%s)", touched ? "touch" : "timer");
  waitRelease();
  line1("Reconnecting Wi-Fi...");
  long ms = joinWiFi(false, true);
  if (ms >= 0) linef(C_GREEN, "Wi-Fi back %.1f s", ms / 1000.0f);
  else line2("NO WI-FI", C_RED);
  wResult(7, ms >= 0, ms);
  return ms >= 0;
}

// ---------- 9. Deep sleep, part 1: go to sleep ----------
void stepDeepGo() {
  wPage(9, "DEEP SLEEP");
  line1("The chip shuts almost all the way");
  line1("down. The screen goes DARK.");
  lineY += 6;
  line2("TO WAKE IT:", C_YELLOW);
  line1("Wait for dark, count to 10, then");
  line1("press the RESET button: the small", C_YELLOW);
  line1("button on the side of the Wemos", C_YELLOW);
  line1("board, next to the USB plug.", C_YELLOW);
  lineY += 6;
  line1("Don't unplug it. Touch won't wake it.");
  rep("STEP 9  Deep sleep. Wake = RESET button on the Wemos board.");
  st.run = RUN_WIFI_DEEP;
  saveSt();
  for (int s = DEEP_SLEEP_COUNT_S; s > 0; s--) { char b[24]; snprintf(b, sizeof(b), "deep sleep in %d", s); footer(b); delay(1000); }
  rep("  Going to deep sleep now. Press RESET to wake.");
  Serial.flush();
  WiFi.disconnect(true);
  screenSleep(true);
  ESP.deepSleep(0);               // sleeps until RESET (D0 is not wired to RST)
}

// ---------- 9. Deep sleep, part 2: woke up (called from setup()) ----------
void stepDeepWoke() {
  st.run = RUN_NONE;
  saveSt();
  wPage(9, "DEEP SLEEP");
  String why = ESP.getResetReason();
  repf("STEP 9  Woke up. Reset reason: %s", why.c_str());
  if (why.indexOf("Deep-Sleep") < 0 && why.indexOf("External") < 0)
    line1("(it woke some other way)", C_ORANGE);
  line2("AWAKE!", C_GREEN);
  line1("Proving it came back whole:");
  long ms = joinWiFi(false, true);
  bool wx = false;
  if (ms >= 0) {
    linef(C_GREEN, "Wi-Fi back %.1f s", ms / 1000.0f);
    wx = getWeather();
    if (wx) linef(C_GREEN, "Weather: %d %s %s", (int)lroundf(wxTemp), tUnit(), wxText(wxCode));
    else line2("No weather", C_RED);
  } else line2("NO WI-FI", C_RED);
  wResult(8, ms >= 0 && wx, ms);
  radioOff();
}

// ---------- start screen + the whole test ----------
// returns false if they went back to the menu
bool wifiStart() {
  Btn go = {10, 206, 220, 50}, chg = {10, 262, 105, 46}, back = {125, 262, 105, 46};
  tft.fillScreen(C_BLACK);
  header("WI-FI + WEATHER");
  centerText("9 steps, about 4 min:", 32, 2, C_WHITE, C_BLACK);
  const char* l[] = {"1 Find network  2 Connect", "3 Internet + time  4 Weather",
                     "5 NWS alerts (US)  6 Signal 60 s", "7 Radio off/on  8 Light sleep",
                     "9 Deep sleep (RESET wakes it)"};
  for (int i = 0; i < 5; i++) centerText(l[i], 56 + i * 13, 1, C_YELLOW, C_BLACK);
  char b[48];
  snprintf(b, sizeof(b), "Wi-Fi: %s", cfg.ssid);
  centerText(b, 132, fitSize(b), C_WHITE, C_BLACK);
  snprintf(b, sizeof(b), "Town: %s", cfg.town);
  centerText(b, 156, fitSize(b), C_WHITE, C_BLACK);
  centerText("Leave it plugged in.", 184, 1, C_GRAY, C_BLACK);
  drawBtn(go, "START", C_GREEN, C_BLACK);
  drawBtn(chg, "CHANGE", C_DKGRAY, C_WHITE);
  drawBtn(back, "MENU", C_DKGRAY, C_WHITE);
  Btn bs[3] = {go, chg, back};
  int k = waitTap(bs, 3);
  if (k == 1) { setupFor = NEXT_WIFI; runSetup(); }   // restarts the board
  return k == 0;
}

// skipStart = came straight from the phone setup. false = went back to the menu
bool runWiFiTest(bool skipStart = false) {
  if (!cfg.ok) { setupFor = NEXT_WIFI; runSetup(); }  // restarts into this test
  if (!skipStart && !wifiStart()) return false;
  rep("========== TEST 2: WI-FI + WEATHER ==========");
  memset(st.wifi, 0, sizeof(st.wifi));
  memset(st.wifiVal, 0, sizeof(st.wifiVal));
  saveSt();
  bool go = stepFind();
  if (go) go = stepConnect();
  if (go) {
    bool net = stepInternet();
    if (net) { stepWeather(); stepAlerts(); }
    stepSignal();
    stepRadio();
    stepLight();
    stepDeepGo();                 // does not come back; RESET wakes it, then stepDeepWoke()
  }
  radioOff();                     // stopped early (no network / no connect)
  return true;
}
