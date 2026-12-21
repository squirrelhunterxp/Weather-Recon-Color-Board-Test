#pragma once
// =====================================================================
//  TestScreen.h  -  TEST 1: SCREEN + TOUCH  (about 4 minutes)
//   0 This way up      1 Practice tap (doesn't count)   2 Calibrate (4 corners)
//   3 Colors + question               4 Backlight + question
//   5 Accuracy (5 targets)            6 Free draw (20 s)
//   7 Buzzer on D0 (optional, skip if you have none)     Results
//  Questions: YES / NO / AGAIN (AGAIN shows that round again)
//  The touch calibration is saved, and Weather Recon Color uses it too.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

int redoCount = 0;

// ---------- 0. This way up ----------
void scrBoot() {
  tft.fillScreen(C_BLACK);
  header("SCREEN + TOUCH");
  upArrow(SCREEN_W / 2, 34, C_GREEN);
  centerText("THIS WAY UP", 86, 2, C_GREEN, C_BLACK);
  centerText("Pin header at the top.", 116, 1, C_WHITE, C_BLACK);
  centerText("These words read right side up.", 128, 1, C_WHITE, C_BLACK);
  centerText("PRESS ANYWHERE", 170, 2, C_YELLOW, C_BLACK);
  centerText("AND HOLD", 194, 2, C_YELLOW, C_BLACK);
  centerText("until it says LET GO.", 222, 1, C_WHITE, C_BLACK);
  centerText("A fingernail works best.", 236, 1, C_GRAY, C_BLACK);
  footer("~4 minutes, 7 rounds");
  rep("SCREEN TEST  Round 0: waiting for a press to start.");
  waitRelease();
  while (true) {
    Press p = capturePress();
    if (p.ok) break;
    tooQuickMsg();
  }
}

// ---------- 1. Practice (doesn't count) ----------
void scrPractice() {
  tft.fillScreen(C_BLACK);
  header("PRACTICE");
  centerText("Doesn't count.", 30, 2, C_YELLOW, C_BLACK);
  centerText("Press FIRM with a", 60, 2, C_WHITE, C_BLACK);
  centerText("fingernail or the", 80, 2, C_WHITE, C_BLACK);
  centerText("back of a pen.", 100, 2, C_WHITE, C_BLACK);
  centerText("ONE press. Not a double tap.", 236, 1, C_WHITE, C_BLACK);
  centerText("HOLD until it says LET GO.", 252, 1, C_YELLOW, C_BLACK);
  centerText("Then lift your finger.", 268, 1, C_WHITE, C_BLACK);
  rep("Round 1  Practice tap (anywhere). Doesn't count.");
  while (true) {
    handsOffReadyGo();
    statusLine("GO - press anywhere, hold", C_GREEN);
    Press p = capturePress();
    if (p.ok) break;
    redoCount++;
    tooQuickMsg();
  }
  bandWord("GOT IT", C_BLACK, C_GREEN);
  statusLine("That's the move. Now for real.");
  delay(1500);
}

// ---------- 2. Calibrate ----------
void scrCalibrate() {
  const int cx[4] = {CAL_IN, SCREEN_W - CAL_IN, CAL_IN, SCREEN_W - CAL_IN};
  const int cy[4] = {CAL_IN, CAL_IN, SCREEN_H - CAL_IN, SCREEN_H - CAL_IN};
  const char* nm[4] = {"top left", "top right", "bottom left", "bottom right"};
  rep("Round 2  Calibrate: 4 corner crosses.");
  while (true) {
    long rx[4], ry[4];
    for (int i = 0; i < 4; i++) {
      while (true) {
        tft.fillScreen(C_BLACK);
        centerText("CALIBRATE", 60, 3, C_WHITE, C_BLACK);
        centerText("Press the cross dead center.", 96, 1, C_WHITE, C_BLACK);
        char b[32];
        snprintf(b, sizeof(b), "corner %d of 4  (%s)", i + 1, nm[i]);
        footer(b);
        handsOffReadyGo();
        drawCross(cx[i], cy[i], C_WHITE);
        statusLine("GO - press the cross, hold", C_GREEN);
        repf("  Corner %d of 4 (%s)", i + 1, nm[i]);
        Press p = capturePress();
        if (p.ok) { rx[i] = p.rx; ry[i] = p.ry; break; }
        redoCount++;
        tooQuickMsg();
      }
    }
    if (buildCal(rx, ry)) break;
    tft.fillScreen(C_BLACK);
    bandWord("REDO", C_WHITE, C_RED);
    statusLine("Corners didn't line up. Again.", C_ORANGE);
    redoCount++;
    delay(2000);
  }
  saveCal();
  tft.fillScreen(C_BLACK);
  bandWord("CALIBRATED", C_BLACK, C_GREEN);
  delay(1200);
}

// ---------- Questions: YES / NO / AGAIN ----------
// returns 1 = YES, 0 = NO, 2 = AGAIN
int askChoice(const char* l1, const char* l2, const char* l3, const char* againWord = "AGAIN") {
  Btn yes = {10, 196, 105, 54}, no = {125, 196, 105, 54}, again = {40, 258, 160, 46};
  while (true) {
    tft.fillScreen(C_BLACK);
    header("QUESTION");
    centerText(l1, 36, 2, C_WHITE, C_BLACK);
    centerText(l2, 60, 2, C_WHITE, C_BLACK);
    centerText(l3, 84, 2, C_WHITE, C_BLACK);
    centerText("Press one, hold till LET GO", 112, 1, C_GRAY, C_BLACK);
    handsOffReadyGo();
    drawBtn(yes, "YES", C_GREEN, C_BLACK);
    drawBtn(no, "NO", C_RED, C_WHITE);
    drawBtn(again, againWord, C_CAMO, C_WHITE);
    Press p = capturePress();
    if (!p.ok) { redoCount++; tooQuickMsg(); continue; }
    int x, y;
    toScreen(p.rx, p.ry, x, y);
    if (inBtn(yes, x, y))   { rep("  Answer: YES");   return 1; }
    if (inBtn(no, x, y))    { rep("  Answer: NO");    return 0; }
    if (inBtn(again, x, y)) { repf("  Answer: %s", againWord); return 2; }
    bandWord("MISSED", C_WHITE, C_RED);
    centerText("Press inside a button. Again.", 112, 1, C_ORANGE, C_BLACK);
    repf("  Missed the buttons (landed %d,%d) - redo", x, y);
    delay(1500);
  }
}

// ---------- 3. Colors ----------
void scrColors() {
  struct { const char* name; uint16_t c; uint16_t txt; } cols[] = {
    {"RED", C_RED, C_WHITE}, {"GREEN", C_GREEN, C_BLACK}, {"BLUE", C_BLUE, C_WHITE},
    {"WHITE", C_WHITE, C_BLACK}, {"BLACK", C_BLACK, C_WHITE}, {"GRAY BARS", 0, C_WHITE}};
  tft.fillScreen(C_BLACK);
  header("COLOR CHECK");
  centerText("6 colors, 2 s each:", 40, 2, C_WHITE, C_BLACK);
  centerText("red, green, blue,", 64, 2, C_YELLOW, C_BLACK);
  centerText("white, black,", 88, 2, C_YELLOW, C_BLACK);
  centerText("gray bars.", 112, 2, C_YELLOW, C_BLACK);
  centerText("Look for dead dots, lines", 236, 1, C_WHITE, C_BLACK);
  centerText("or wrong colors. Don't touch.", 250, 1, C_WHITE, C_BLACK);
  rep("Round 3  Colors: 6 screens, 2 s each.");
  handsOffReadyGo();
  for (int i = 0; i < 6; i++) {
    if (i < 5) tft.fillScreen(cols[i].c);
    else {
      for (int k = 0; k < 8; k++) {           // 8 gray steps, black -> white
        uint8_t v = k * 255 / 7;
        uint16_t g = ((v >> 3) << 11) | ((v >> 2) << 5) | (v >> 3);
        tft.fillRect(0, k * (SCREEN_H / 8), SCREEN_W, SCREEN_H / 8, g);
      }
    }
    char b[32];
    snprintf(b, sizeof(b), "%s  %d of 6", cols[i].name, i + 1);
    uint16_t bg = (i < 5) ? cols[i].c : C_BLACK;
    centerText(b, 150, 2, cols[i].txt, bg);
    repf("  Color %d of 6: %s", i + 1, cols[i].name);
    delay(2000);
  }
}

// ---------- 4. Backlight ----------
void setBacklight(int pct) {
  if (pct >= 100) { analogWrite(TFT_LED, 0); digitalWrite(TFT_LED, HIGH); }
  else if (pct <= 0) { analogWrite(TFT_LED, 0); digitalWrite(TFT_LED, LOW); }
  else analogWrite(TFT_LED, pct * 255 / 100);
}

void scrBacklight() {
  rep("Round 4  Backlight: 100% -> 50% -> 15% -> OFF -> 100%. 2 s each.");
  tft.fillScreen(C_WHITE);
  centerText("BACKLIGHT", 60, 3, C_BLACK, C_WHITE);
  centerText("Just watch it dim.", 100, 2, C_BLACK, C_WHITE);
  centerText("It goes dark for 2 s.", 124, 2, C_BLACK, C_WHITE);
  centerText("That's on purpose.", 148, 2, C_BLACK, C_WHITE);
  centerText("Don't touch. Starts in 3 s.", 176, 1, C_BLACK, C_WHITE);
  delay(3000);
  int steps[] = {100, 50, 15, 0, 100};
  const char* names[] = {"100%", "50%", "15%", "OFF", "100% again"};
  for (int i = 0; i < 5; i++) {
    tft.fillRect(0, 200, SCREEN_W, 30, C_WHITE);
    char b[32];
    snprintf(b, sizeof(b), "%s  %d of 5", names[i], i + 1);
    centerText(b, 205, 2, C_BLACK, C_WHITE);
    setBacklight(steps[i]);
    repf("  Backlight %s", names[i]);
    delay(2000);
  }
  setBacklight(100);
}

// ---------- 5. Accuracy ----------
void scrAccuracy() {
  const int tx[5] = {40, SCREEN_W - 40, SCREEN_W / 2, 40, SCREEN_W - 40};
  const int ty[5] = {40, 40, SCREEN_H / 2, SCREEN_H - 40, SCREEN_H - 40};
  int errs[5];
  rep("Round 5  Accuracy: 5 targets.");
  for (int i = 0; i < 5; i++) {
    Press p;
    while (true) {
      tft.fillScreen(C_BLACK);
      centerText("ACCURACY", 60, 3, C_WHITE, C_BLACK);
      char b[32];
      snprintf(b, sizeof(b), "target %d of 5", i + 1);
      footer(b);
      handsOffReadyGo();
      if (i == 2) tft.fillRect(0, 50, SCREEN_W, 40, C_BLACK);  // keep the center clear
      drawCross(tx[i], ty[i], C_YELLOW);
      statusLine("GO - press the cross, hold", C_GREEN);
      p = capturePress();
      if (p.ok) break;
      redoCount++;
      tooQuickMsg();
    }
    int x, y;
    toScreen(p.rx, p.ry, x, y);
    int dx = x - tx[i], dy = y - ty[i];
    int e = (int)(sqrtf((float)(dx * dx + dy * dy)) + 0.5f);
    errs[i] = e;
    tft.fillCircle(constrain(x, 0, SCREEN_W - 1), constrain(y, 0, SCREEN_H - 1), 5, e <= PASS_PX ? C_GREEN : C_RED);
    char b[32];
    snprintf(b, sizeof(b), "off by %d px  %s", e, e <= PASS_PX ? "GOOD" : "MISS");
    statusLine(b, e <= PASS_PX ? C_GREEN : C_RED);
    repf("  Target %d of 5 at (%d,%d) landed (%d,%d)  off by %d px  %s",
         i + 1, tx[i], ty[i], x, y, e, e <= PASS_PX ? "GOOD" : "MISS");
    delay(1500);
  }
  int sum = 0, worst = 0;
  for (int i = 0; i < 5; i++) { sum += errs[i]; if (errs[i] > worst) worst = errs[i]; }
  st.avgPx = constrain(sum / 5, 0, 255);
  st.worstPx = constrain(worst, 0, 255);
  st.scr[2] = worst <= PASS_PX ? R_PASS : R_FAIL;
  repf("  Accuracy: average %d px, worst %d px -> %s", sum / 5, worst, resWord(st.scr[2]));
}

// ---------- 6. Free draw ----------
void scrDraw() {
  tft.fillScreen(C_BLACK);
  header("FREE DRAW");
  centerText("Draw all over the screen.", 40, 1, C_WHITE, C_BLACK);
  centerText("Corners and edges too.", 54, 1, C_WHITE, C_BLACK);
  centerText("Gaps in your line = weak spot.", 68, 1, C_YELLOW, C_BLACK);
  rep("Round 6  Free draw, 20 s.");
  handsOffReadyGo();
  uint32_t t0 = millis();
  uint32_t total = DRAW_SECONDS * 1000UL;
  int dots = 0, lastSec = -1;
  while (millis() - t0 < total) {
    uint32_t left = total - (millis() - t0);
    int sec = (left + 999) / 1000;
    if (sec != lastSec) { lastSec = sec; progressBar(SCREEN_H - 14, 12, (float)left / total, C_GREEN); }
    if (isTouched()) {
      TS_Point tp = ts.getPoint();
      int x, y;
      toScreen(tp.x, tp.y, x, y);
      if (y > 24 && y < SCREEN_H - 16) { tft.fillCircle(x, y, 2, C_YELLOW); dots++; }
    }
    delay(4);
    yield();
  }
  bandWord("STOP", C_WHITE, C_RED);
  repf("  Draw done: %d dots", dots);
  delay(1200);
  waitRelease();
}

// ---------- 7. Buzzer (optional) ----------
void scrBuzzer() {
  rep("Round 7  Buzzer on D0 (optional).");
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Btn play = {10, 196, 220, 50}, none = {10, 256, 220, 44};
  tft.fillScreen(C_BLACK);
  header("BUZZER (OPTIONAL)");
  centerWrap("Only if you wired a buzzer: + to D0, - to GND.", 40, 2, C_WHITE, C_BLACK, 3);
  centerWrap("The kit doesn't come with one, so NO BUZZER is fine.", 120, 1, C_GRAY, C_BLACK, 3);
  drawBtn(play, "PLAY BEEPS", C_GREEN, C_BLACK);
  drawBtn(none, "NO BUZZER", C_DKGRAY, C_WHITE);
  Btn b2[2] = {play, none};
  if (waitTap(b2, 2) == 1) { st.scr[3] = R_SKIP; rep("  No buzzer: SKIP"); return; }
  int a;
  do {
    tft.fillScreen(C_BLACK);
    header("BUZZER (OPTIONAL)");
    bandWord("LISTEN", C_BLACK, C_YELLOW);
    rep("  Playing: low, middle, high, chirp");
    tone16(600, 300); delay(150);
    tone16(1000, 300); delay(150);
    tone16(2000, 300); delay(250);
    for (int f = 1200; f <= 2600; f += 200) tone16(f, 30);
    a = askChoice("Did you hear", "3 beeps and", "a chirp?");
  } while (a == 2);
  st.scr[3] = a == 1 ? R_PASS : R_FAIL;
}

// ---------- the whole test ----------
void runScreenTest() {
  rep("========== TEST 1: SCREEN + TOUCH ==========");
  redoCount = 0;
  memset(st.scr, 0, sizeof(st.scr));
  scrBoot();
  scrPractice();
  scrCalibrate();
  int a;
  do { scrColors(); a = askChoice("All 6 colors", "looked right?", "(no dead dots)"); } while (a == 2);
  st.scr[0] = a == 1 ? R_PASS : R_FAIL;
  do { scrBacklight(); a = askChoice("Did the screen", "dim, go dark,", "and come back?"); } while (a == 2);
  st.scr[1] = a == 1 ? R_PASS : R_FAIL;
  scrAccuracy();
  scrDraw();
  scrBuzzer();
  st.redos = constrain(redoCount, 0, 255);
  saveSt();
  rep("---- SCREEN + TOUCH results ----");
  repf("Screen colors  : %s", resWord(st.scr[0]));
  repf("Backlight      : %s", resWord(st.scr[1]));
  repf("Touch accuracy : %s  (avg %d px, worst %d px, pass <= %d)", resWord(st.scr[2]), st.avgPx, st.worstPx, PASS_PX);
  repf("Buzzer on D0   : %s", resWord(st.scr[3]));
  repf("Redos          : %d", st.redos);
}
