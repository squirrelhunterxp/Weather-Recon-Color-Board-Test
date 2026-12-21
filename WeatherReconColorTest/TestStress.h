#pragma once
// =====================================================================
//  TestStress.h  -  TEST 3: STRESS (optional, about 45 minutes)
//   1 Unplug during a weather download   2 Wi-Fi drop (the board fakes it)
//   3 Screen spam during downloads       4 10 RESET presses
//   5 30-minute run, weather every 5 min (memory-leak check)
//  Every instruction and result screen WAITS for OK, a heads-up comes
//  before every hands-on part, nothing goes away on a timer, every part
//  can be skipped. Progress is saved, so unplugging or RESET picks up
//  where it left off.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

const char* partName[5] = {"Unplug mid-download", "Wi-Fi drop", "Screen spam",
                           "10 RESETs", "30-min run"};
char partTitle[24] = "";
void setPart(int n) { snprintf(partTitle, sizeof(partTitle), "PART %d of 5", n); }

// ---------- Screens that WAIT for OK (nothing on a timer) ----------
// Up to 8 lines, size 2 (20 letters max each). Returns 1 = left button, 0 = right button.
int askOk(const char* title, const char* const* L, int n,
          const char* left = "OK", const char* right = nullptr, uint16_t titleColor = C_YELLOW) {
  Btn bl = {right ? 10 : 40, 250, right ? 135 : 160, 48};
  Btn br = {155, 250, 75, 48};
  while (true) {
    tft.fillScreen(C_BLACK);
    header(partTitle);
    centerText(title, 30, 2, titleColor, C_BLACK);
    for (int i = 0; i < n && i < 8; i++) centerText(L[i], 56 + i * 23, 2, C_WHITE, C_BLACK);
    drawBtn(bl, left, C_GREEN, C_BLACK);
    if (right) drawBtn(br, right, C_DKGRAY, C_WHITE);
    footer("Press a button, hold till LET GO");
    waitRelease();
    Press p = capturePress();
    if (!p.ok) { tooQuickMsg(); continue; }
    if (!calOk) return 1;
    int x, y;
    toScreen(p.rx, p.ry, x, y);
    if (inBtn(bl, x, y)) { repf("  [%s] pressed on: %s", left, title); return 1; }
    if (right && inBtn(br, x, y)) { repf("  [%s] pressed on: %s", right, title); return 0; }
    bandWord("MISSED", C_WHITE, C_RED);
    footer("Press inside a button. Again.");
    delay(1200);
  }
}

// Result screen for one part: waits for OK
void showPartResult(int i, bool ok, const char* const* L, int n) {
  st.sres[i] = ok ? R_PASS : R_FAIL;
  repf("PART %d %s : %s", i + 1, partName[i], ok ? "PASS" : "FAIL");
  askOk(ok ? "PASS" : "FAIL", L, n, "NEXT", nullptr, ok ? C_GREEN : C_RED);
}


// Draws a big "working" screen (no button: the board is busy)
void busyScreen(const char* big, uint16_t bg, const char* l1, const char* l2 = "", const char* l3 = "") {
  tft.fillScreen(C_BLACK);
  header(partTitle);
  tft.fillRect(0, 40, SCREEN_W, 70, bg);
  uint8_t sz = textW(big, 4) <= SCREEN_W - 8 ? 4 : 3;
  centerText(big, 75 - textH(sz) / 2, sz, bg == C_YELLOW || bg == C_GREEN ? C_BLACK : C_WHITE, bg);
  centerText(l1, 130, 2, C_WHITE, C_BLACK);
  centerText(l2, 154, 2, C_WHITE, C_BLACK);
  centerText(l3, 178, 2, C_WHITE, C_BLACK);
}

// ================= PART 1: unplug during a weather download =================
void part1Start() {
  setPart(1);
  const char* L[] = {"You will UNPLUG the", "USB cable while I", "download weather.", "",
                     "UNPLUG NOW will stay", "on screen until you", "pull it. Then plug", "it back in."};
  if (!askOk("NEXT PART", L, 8, "OK", "SKIP")) { st.sres[0] = R_SKIP; st.part = 2; st.phase = 0; saveSt(); return; }
  rep("PART 1  Unplug during a weather download");
  busyScreen("WI-FI", C_DKGRAY, "Getting ready...");
  if (joinWiFi(true) < 0) {
    const char* F[] = {"Couldn't join", "your Wi-Fi, so no", "download to unplug", "during."};
    showPartResult(0, false, F, 4); st.part = 2; st.phase = 0; saveSt(); return;
  }
  st.phase = 1; st.dlCount = 0; st.inDl = 0; saveSt();
  while (true) {                       // runs until he pulls the cable
    st.dlCount++; st.inDl = 1; saveSt();
    char b[24]; snprintf(b, sizeof(b), "download #%u", st.dlCount);
    busyScreen("UNPLUG NOW", C_RED, "Pull the USB cable", "while it says", "DOWNLOADING");
    centerText("DOWNLOADING", 220, 3, C_YELLOW, C_BLACK);
    centerText(b, 254, 2, C_GRAY, C_BLACK);
    repf("  Download #%u starting", st.dlCount);
    getWeather();
    st.inDl = 0; saveSt();
    tft.fillRect(0, 215, SCREEN_W, 60, C_BLACK);
    centerText("between downloads", 226, 2, C_GRAY, C_BLACK);
    delay(400);
  }
}

void part1Back() {                     // booted with part 1 running = he unplugged
  setPart(1);
  bool mid = st.inDl;
  String why = ESP.getResetReason();
  repf("PART 1  Back after the unplug. Download #%u, mid-download: %s, reset reason: %s",
       st.dlCount, mid ? "YES" : "no", why.c_str());
  char l2[24]; snprintf(l2, sizeof(l2), "download #%u", st.dlCount);
  const char* L[] = {"You unplugged me", "during", l2,
                     mid ? "MID-DOWNLOAD: yes" : "(between downloads)", "",
                     "Press CHECK and I'll", "prove I recovered."};
  askOk("WELCOME BACK", L, 7, "CHECK");
  busyScreen("CHECKING", C_YELLOW, "Joining Wi-Fi +", "getting weather...");
  long ms = joinWiFi(true);
  bool wx = ms >= 0 && getWeather();
  char a[24], b[24];
  snprintf(a, sizeof(a), "Wi-Fi back %.1f s", ms / 1000.0f);
  snprintf(b, sizeof(b), "Weather %d F", (int)lroundf(wxTemp));
  const char* R[] = {"Recovered from the", "unplug.", ms >= 0 ? a : "No Wi-Fi", wx ? b : "No weather",
                     mid ? "Caught mid-download." : "Missed the download:", mid ? "" : "AGAIN to try again."};
  st.phase = 0; st.inDl = 0;
  if (!mid && ms >= 0 && wx) {
    // recovered fine, but the unplug landed between downloads: offer AGAIN
    st.sres[0] = R_PASS;
    if (askOk("PASS", R, 6, "AGAIN", "NEXT", C_GREEN)) { st.part = 1; saveSt(); part1Start(); return; }
    rep("PART 1 Unplug : PASS (between downloads)");
  } else {
    showPartResult(0, ms >= 0 && wx, R, 5);
  }
  radioOff();
  st.part = 2; saveSt();
}

// ================= PART 2: Wi-Fi drop (the board fakes it) =================
void part2() {
  setPart(2);
  const char* L[] = {"I'll cut my own", "Wi-Fi for 60 s to", "fake a drop.", "",
                     "Watch for NO WI-FI", "and the offline", "timer. Then I come", "back by myself."};
  if (!askOk("NEXT PART", L, 8, "OK", "SKIP")) { st.sres[1] = R_SKIP; st.part = 3; saveSt(); return; }
  st.phase = 1; saveSt();
  rep("PART 2  Wi-Fi drop (faked by cutting the radio)");
  busyScreen("ONLINE?", C_DKGRAY, "Joining Wi-Fi...");
  bool before = joinWiFi(true) >= 0 && getWeather();
  char t[24]; snprintf(t, sizeof(t), "%d F  %s", (int)lroundf(wxTemp), wxText(wxCode));
  busyScreen("ONLINE", C_GREEN, before ? t : "no weather", "Cutting Wi-Fi in 3 s");
  delay(3000);
  radioOff();
  rep("  Wi-Fi CUT");
  uint32_t t0 = millis();
  int last = -1;
  while (millis() - t0 < DROP_S * 1000UL) {
    int s = (millis() - t0) / 1000;
    if (s != last) {
      last = s;
      char b[24]; snprintf(b, sizeof(b), "offline %d:%02d", s / 60, s % 60);
      if (s == 0) busyScreen("NO WI-FI", C_RED, "Showing the last", "weather I had:", t);
      tft.fillRect(0, 210, SCREEN_W, 40, C_BLACK);
      centerText(b, 220, 3, C_ORANGE, C_BLACK);
    }
    delay(50);
  }
  busyScreen("WI-FI BACK", C_YELLOW, "Reconnecting by", "myself...");
  rep("  Wi-Fi allowed back, reconnecting");
  long ms = -1;
  for (int tryN = 1; tryN <= 3 && ms < 0; tryN++) ms = joinWiFi(true);
  bool wx = ms >= 0 && getWeather();
  char a[24], b[24];
  snprintf(a, sizeof(a), "Back in %.1f s", ms / 1000.0f);
  snprintf(b, sizeof(b), "Weather %d F", (int)lroundf(wxTemp));
  const char* R[] = {"Dropped 60 s,", "then came back", "by itself.", ms >= 0 ? a : "Did NOT reconnect", wx ? b : "No weather"};
  radioOff();
  st.phase = 0; st.part = 3; saveSt();
  showPartResult(1, ms >= 0 && wx, R, 5);
  saveSt();
}

// ================= PART 3: screen spam during downloads =================
void part3() {
  setPart(3);
  const char* L[] = {"I'll download the", "weather 5 times.", "", "While I do: TAP,", "HOLD, DOUBLE-TAP",
                     "all over the screen.", "Try to break me.", "Press OK to start."};
  if (!askOk("NEXT PART", L, 8, "OK", "SKIP")) { st.sres[2] = R_SKIP; st.part = 4; saveSt(); return; }
  st.phase = 1; saveSt();
  rep("PART 3  Screen spam during 5 downloads");
  busyScreen("SPAM ME", C_ORANGE, "Joining Wi-Fi...");
  joinWiFi(true);
  int good = 0, presses = 0;
  bool wasDown = false;
  for (int i = 1; i <= SPAM_DOWNLOADS; i++) {
    char b[24]; snprintf(b, sizeof(b), "download %d of %d", i, SPAM_DOWNLOADS);
    busyScreen("SPAM ME", C_ORANGE, "Tap, hold, double-", "tap everywhere!", b);
    if (getWeather()) good++;
    // 4 s of spam time between downloads: draw every touch
    uint32_t t0 = millis();
    while (millis() - t0 < 4000) {
      bool down = isTouched();
      if (down) {
        TS_Point p = ts.getPoint();
        int x, y;
        if (toScreen(p.x, p.y, x, y)) tft.fillCircle(constrain(x, 0, 239), constrain(y, 0, 319), 3, C_YELLOW);
      }
      if (down && !wasDown) presses++;
      wasDown = down;
      delay(10);
    }
    repf("  Download %d: good so far %d, presses so far %d, free RAM %u", i, good, presses, ESP.getFreeHeap());
  }
  radioOff();
  char a[24], b[24];
  snprintf(a, sizeof(a), "%d of %d downloads OK", good, SPAM_DOWNLOADS);
  snprintf(b, sizeof(b), "%d presses taken", presses);
  const char* R[] = {"Survived the spam.", "", a, b, "No freeze, no restart."};
  st.phase = 0; st.part = 4; saveSt();
  showPartResult(2, good == SPAM_DOWNLOADS, R, good == SPAM_DOWNLOADS ? 5 : 4);
  saveSt();
}

// ================= PART 4: 10 RESET presses =================
void part4Screen() {
  setPart(4);
  char b[24]; snprintf(b, sizeof(b), "%u of %d", st.resetCount, RESETS_NEEDED);
  busyScreen(b, C_CAMO, "Press RESET now:", "small button on the", "side of the Wemos.");
  centerText("One press. Wait for", 214, 2, C_YELLOW, C_BLACK);
  centerText("this number to go up.", 238, 2, C_YELLOW, C_BLACK);
  footer("Unplugging counts too, but use RESET");
}
void part4Start() {
  setPart(4);
  const char* L[] = {"Press the RESET", "button 10 times:", "the small button on", "the side of the",
                     "Wemos, by the USB.", "", "One press, wait for", "the count, again."};
  if (!askOk("NEXT PART", L, 8, "OK", "SKIP")) { st.sres[3] = R_SKIP; st.part = 5; saveSt(); return; }
  rep("PART 4  10 RESET presses");
  st.phase = 1; st.resetCount = 0; saveSt();
  part4Screen();
  while (true) { delay(50); yield(); }   // waits for RESET
}
void part4Back() {                        // every boot during part 4 = one press
  st.resetCount++;
  saveSt();
  repf("PART 4  Restart %u of %d  (reason: %s)", st.resetCount, RESETS_NEEDED, ESP.getResetReason().c_str());
  if (st.resetCount < RESETS_NEEDED) { part4Screen(); while (true) { delay(50); yield(); } }
  setPart(4);
  const char* R[] = {"10 of 10 restarts.", "Came back every time.", "Progress was kept", "through all of them."};
  st.phase = 0; st.part = 5; saveSt();
  showPartResult(3, true, R, 4);
  saveSt();
}

// ================= PART 5: 30-minute run =================
void part5() {
  setPart(5);
  const char* L[] = {"30 minutes. Weather", "every 5 min, 7 in", "all, the way the", "weather station will.",
                     "", "Leave me alone.", "It stays plugged in.", "OK to start."};
  if (!askOk("NEXT PART", L, 8, "OK", "SKIP")) { st.sres[4] = R_SKIP; st.part = 9; saveSt(); return; }
  st.phase = 1; saveSt();
  rep("PART 5  30-minute run, update every 5 min");
  uint32_t heap[RUN_UPDATES]; int good = 0; long joinMs[RUN_UPDATES];
  uint32_t start = millis();
  for (int k = 0; k < RUN_UPDATES; k++) {
    uint32_t due = start + (uint32_t)k * RUN_EVERY_MIN * 60000UL;
    while ((int32_t)(millis() - due) < 0) {          // countdown, updated every second
      uint32_t left = (due - millis()) / 1000;
      char b[24]; snprintf(b, sizeof(b), "next in %lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
      tft.fillRect(0, 196, SCREEN_W, 26, C_BLACK);
      centerText(b, 200, 2, C_YELLOW, C_BLACK);
      delay(1000);
    }
    char u[24]; snprintf(u, sizeof(u), "UPDATE %d of %d", k + 1, RUN_UPDATES);
    busyScreen(u, C_CAMO, "Joining + weather...");
    joinMs[k] = joinWiFi(true);
    bool ok = joinMs[k] >= 0 && getWeather();
    radioOff();
    if (ok) good++;
    heap[k] = ESP.getFreeHeap();
    repf("  Update %d of %d: %s, join %ld ms, free RAM %u, fragmentation %u%%",
         k + 1, RUN_UPDATES, ok ? "OK" : "FAIL", joinMs[k], heap[k], ESP.getHeapFragmentation());
    // status screen with a small RAM chart (one bar per update)
    char a[24], b[24];
    snprintf(a, sizeof(a), "%d F  %s", (int)lroundf(wxTemp), wxText(wxCode));
    snprintf(b, sizeof(b), "%d of %d good", good, k + 1);
    busyScreen(u, ok ? C_GREEN : C_RED, a, b);
    centerText("free memory, each update:", 232, 1, C_GRAY, C_BLACK);
    for (int j = 0; j <= k; j++) {
      int h = constrain((int)(heap[j] / 1000), 0, 50);
      tft.fillRect(30 + j * 26, 296 - h, 18, h, C_GREEN);
    }
  }
  bool noLeak = heap[RUN_UPDATES - 1] + 2000 >= heap[0];
  char a[24], b[24], c[24];
  snprintf(a, sizeof(a), "%d of %d updates OK", good, RUN_UPDATES);
  snprintf(b, sizeof(b), "RAM %lu -> %lu", (unsigned long)heap[0], (unsigned long)heap[RUN_UPDATES - 1]);
  snprintf(c, sizeof(c), "join %ld ms (last)", joinMs[RUN_UPDATES - 1]);
  const char* R[] = {"30 minutes done.", a, b, noLeak ? "No memory leak." : "MEMORY SHRANK!", c};
  repf("PART 5 summary: %d/%d OK, RAM %lu -> %lu, leak %s", good, RUN_UPDATES,
       (unsigned long)heap[0], (unsigned long)heap[RUN_UPDATES - 1], noLeak ? "no" : "YES");
  st.phase = 0; st.part = 9; saveSt();
  showPartResult(4, good == RUN_UPDATES && noLeak, R, 5);
  saveSt();
}

// ================= Crash / unplug in the middle of parts 2, 3, 5 =================
void unexpectedRestart() {
  int i = st.part - 1;
  setPart(st.part);
  String why = ESP.getResetReason();
  repf("PART %d  I RESTARTED in the middle! reason: %s", st.part, why.c_str());
  char r[24]; snprintf(r, sizeof(r), "(%s)", why.c_str());
  const char* L[] = {"I restarted in the", "middle of this part.", r, "",
                     "If you unplugged or", "pressed RESET, that's", "why. If not, it's", "a crash."};
  st.sres[i] = R_FAIL;
  st.phase = 0; st.part = st.part + 1 > 5 ? 9 : st.part + 1; saveSt();
  askOk("RESTARTED", L, 8, "NEXT", nullptr, C_RED);
}


// ================= start + the whole test =================
bool stressStart() {
  Btn go = {10, 206, 220, 50}, back = {40, 262, 160, 46};
  tft.fillScreen(C_BLACK);
  header("STRESS TEST");
  centerText("5 parts, ~45 min:", 32, 2, C_WHITE, C_BLACK);
  const char* l[] = {"1 Unplug + replug", "2 Wi-Fi drop", "3 Screen spam", "4 Ten RESET presses", "5 30-minute run"};
  for (int i = 0; i < 5; i++) centerText(l[i], 58 + i * 20, 2, C_YELLOW, C_BLACK);
  centerText("Every screen waits for your OK.", 166, 1, C_WHITE, C_BLACK);
  centerText("Any part can be skipped.", 180, 1, C_GRAY, C_BLACK);
  drawBtn(go, "START", C_GREEN, C_BLACK);
  drawBtn(back, "MENU", C_DKGRAY, C_WHITE);
  Btn bs[2] = {go, back};
  return waitTap(bs, 2) == 0;
}

// resume = the board restarted while the stress test was running.
// false = went back to the menu without running it
bool runStressTest(bool resume = false) {
  if (!resume) {
    if (!cfg.ok) { setupFor = NEXT_STRESS; runSetup(); }   // restarts into this test
    if (!stressStart()) return false;
    rep("========== TEST 3: STRESS ==========");
    clearStress();
    st.run = RUN_STRESS; st.part = 1; st.phase = 0;
    saveSt();
  } else {
    repf("STRESS: back after a restart. Part %u, phase %u", st.part, st.phase);
    if (st.part == 1 && st.phase == 1) part1Back();
    else if (st.part == 4 && st.phase == 1) part4Back();
    else if ((st.part == 2 || st.part == 3 || st.part == 5) && st.phase == 1) unexpectedRestart();
  }
  if (st.part == 1) part1Start();
  if (st.part == 2) part2();
  if (st.part == 3) part3();
  if (st.part == 4) part4Start();
  if (st.part == 5) part5();
  st.part = 9; st.run = RUN_NONE;
  radioOff();
  saveSt();
  rep("---- STRESS results ----");
  for (int i = 0; i < STR_N; i++) repf("%d %-20s: %s", i + 1, partName[i], resWord(st.sres[i]));
  return true;
}
