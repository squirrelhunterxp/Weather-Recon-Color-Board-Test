#pragma once
// =====================================================================
//  Menu.h  -  the start menu and the RESULTS page
//  Quick tap on a button (no need to hold on the menu).
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

const Btn M_SCREEN = {10, 32, 220, 52};
const Btn M_WIFI   = {10, 90, 220, 52};
const Btn M_STRESS = {10, 148, 220, 52};
const Btn M_RES    = {10, 206, 220, 40};
const Btn M_SETUP  = {10, 276, 220, 36};

// a menu button: big name on the left, its last result on the right
void menuBtn(const Btn& b, const char* num, const char* name, const char* sub, const uint8_t* r, int n) {
  int pass, fail;
  int ran = resCount(r, n, pass, fail);
  uint16_t edge = ran == 0 ? C_GRAY : fail ? C_RED : C_GREEN;
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 8, C_DKGRAY);
  tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, edge);
  tft.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 7, edge);
  tft.setTextColor(C_YELLOW, C_DKGRAY); tft.setTextSize(2);
  tft.setCursor(b.x + 8, b.y + 8); tft.print(num);
  tft.setTextColor(C_WHITE, C_DKGRAY);
  tft.setCursor(b.x + 30, b.y + 8); tft.print(name);
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_DKGRAY);
  tft.setCursor(b.x + 30, b.y + 30); tft.print(sub);
  char s[16];
  if (ran == 0) strcpy(s, "not run");
  else if (fail) snprintf(s, sizeof(s), "%d FAIL", fail);
  else snprintf(s, sizeof(s), "%d PASS", pass);
  tft.setTextColor(edge, C_DKGRAY);
  tft.setCursor(b.x + b.w - 8 - textW(s, 1), b.y + 40); tft.print(s);
}

void drawMenu() {
  tft.fillScreen(C_BLACK);
  headerBar("BOARD TEST v" TEST_VERSION);
  menuBtn(M_SCREEN, "1", "SCREEN+TOUCH", "colors, backlight, touch ~4 min", st.scr, SCR_N);
  menuBtn(M_WIFI,   "2", "WI-FI+WEATHER", "Wi-Fi, weather, sleep  ~4 min", st.wifi, WIFI_N);
  menuBtn(M_STRESS, "3", "STRESS", "optional, ~45 min", st.sres, STR_N);
  drawBtn(M_RES, "RESULTS", C_CAMO, C_WHITE);
  char b[48];
  if (cfg.ok) snprintf(b, sizeof(b), "Wi-Fi: %s", cfg.ssid);
  else strcpy(b, "Wi-Fi: not set up yet");
  centerText(b, 252, 1, cfg.ok ? C_WHITE : C_ORANGE, C_BLACK);
  if (cfg.ok) { snprintf(b, sizeof(b), "Town: %s %s", cfg.town, cfg.state); centerText(b, 264, 1, C_WHITE, C_BLACK); }
  drawBtn(M_SETUP, cfg.ok ? "CHANGE WI-FI / TOWN" : "SET UP WI-FI / TOWN", C_BLACK, C_GRAY);
}

// ---------------- RESULTS ----------------
void reportAll() {
  rep("==================== ALL RESULTS ====================");
  rep("(copy everything from here down into a GitHub issue)");
  reportBoard();
  rep("TEST 1 SCREEN + TOUCH");
  const char* sn[SCR_N] = {"Screen colors", "Backlight", "Touch accuracy", "Buzzer on D0"};
  for (int i = 0; i < SCR_N; i++) repf("  %-15s: %s", sn[i], resWord(st.scr[i]));
  if (st.scr[2]) repf("  touch avg %d px, worst %d px, redos %d", st.avgPx, st.worstPx, st.redos);
  rep("TEST 2 WI-FI + WEATHER");
  for (int i = 0; i < WIFI_N; i++) repf("  %d %-14s: %s  (%d)", i + 1, wifiName[i], resWord(st.wifi[i]), st.wifiVal[i]);
  repf("  town: %s, %s (%s)  units %s", cfg.ok ? cfg.town : "-", cfg.state, cfg.cc, cfg.metric ? "C" : "F");
  rep("TEST 3 STRESS");
  for (int i = 0; i < STR_N; i++) repf("  %d %-20s: %s", i + 1, partName[i], resWord(st.sres[i]));
  rep("=====================================================");
}

void showResults() {
  tft.fillScreen(C_BLACK);
  headerBar("RESULTS");
  int y = 30;
  auto row = [&](const char* name, uint8_t r) {
    tft.setTextSize(1);
    tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(14, y); tft.print(name);
    const char* w = resWord(r);
    tft.setTextColor(resColor(r), C_BLACK); tft.setCursor(SCREEN_W - 12 - textW(w, 1), y); tft.print(w);
    y += 10;
  };
  auto title = [&](const char* t) {
    tft.setTextSize(1); tft.setTextColor(C_YELLOW, C_BLACK); tft.setCursor(6, y); tft.print(t); y += 11;
  };
  title("1 SCREEN + TOUCH");
  const char* sn[SCR_N] = {"Screen colors", "Backlight", "Touch accuracy", "Buzzer on D0 (optional)"};
  for (int i = 0; i < SCR_N; i++) row(sn[i], st.scr[i]);
  y += 2;
  title("2 WI-FI + WEATHER");
  for (int i = 0; i < WIFI_N; i++) row(wifiName[i], st.wifi[i]);
  y += 2;
  title("3 STRESS (optional)");
  for (int i = 0; i < STR_N; i++) row(partName[i], st.sres[i]);
  centerText("Full report: Serial Monitor 115200", 262, 1, C_GRAY, C_BLACK);
  Btn back = {40, 276, 160, 38};
  drawBtn(back, "MENU", C_CAMO, C_WHITE);
  reportAll();
  waitTap(&back, 1);
}

// one test just finished: show its results, then the menu
void afterTest() { showResults(); }

void runMenu() {
  for (;;) {
    drawMenu();
    Btn bs[5] = {M_SCREEN, M_WIFI, M_STRESS, M_RES, M_SETUP};
    int k = waitTap(bs, 5);
    switch (k) {
      case 0: runScreenTest(); afterTest(); break;
      case 1: if (runWiFiTest()) afterTest(); break;   // a full run ends in deep sleep; RESET shows the results
      case 2: if (runStressTest()) afterTest(); break;
      case 3: showResults(); break;
      case 4: setupFor = NEXT_NONE; runSetup(); break;   // restarts the board
    }
  }
}
