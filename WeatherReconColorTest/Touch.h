#pragma once
// =====================================================================
//  Touch.h  -  pressure-touch reading, HANDS OFF -> READY -> GO,
//  press-and-hold capture, corner calibration, save to EEPROM
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

bool isTouched() { return ts.touched(); }

// Finger is off for RELEASE_MS in a row
void waitRelease() {
  uint32_t offSince = millis();
  while (millis() - offSince < RELEASE_MS) {
    if (isTouched()) offSince = millis();
    delay(5);
    yield();
  }
}

// HANDS OFF -> READY -> GO.  Nothing starts while the screen is pressed.
void handsOffReadyGo() {
  if (isTouched()) {
    bandWord("HANDS OFF", C_BLACK, C_ORANGE);
    rep("HANDS OFF (screen was pressed)");
  }
  uint32_t offSince = millis();
  while (millis() - offSince < HANDS_OFF_MS) {
    if (isTouched()) offSince = millis();
    delay(5);
    yield();
  }
  bandWord("READY", C_BLACK, C_YELLOW);
  delay(700);
  bandWord("GO", C_BLACK, C_GREEN);
  delay(450);
  bandClear();
}

// Result of one press
struct Press { bool ok; long rx, ry; uint32_t heldMs; };

// Wait for one press-and-hold.  Averages the raw touch while held.
// Shows "LET GO!" at HOLD_MS and waits for the finger to come off.
// Let go before TOO_QUICK_MS = ok=false (caller shows "Too quick").
Press capturePress() {
  Press p = {false, 0, 0, 0};
  uint32_t waitStart = millis();
  bool warned = false;
  while (!isTouched()) {
    delay(5);
    yield();
    if (!warned && millis() - waitStart > 30000) {
      rep("Still waiting for a press (30 s). Nothing wrong, just waiting.");
      footer("Still waiting - press FIRM");
      warned = true;
    }
  }
  uint32_t t0 = millis();
  long sx = 0, sy = 0;
  int n = 0, skip = 2;            // first samples bounce, skip them
  uint32_t lastOn = millis();
  bool letGoShown = false;
  while (true) {
    if (isTouched()) {
      lastOn = millis();
      TS_Point tp = ts.getPoint();
      if (skip > 0) skip--;
      else if (!letGoShown) { sx += tp.x; sy += tp.y; n++; }
    } else if (millis() - lastOn >= RELEASE_MS) {
      break;                      // finger is off
    }
    if (!letGoShown && millis() - t0 >= HOLD_MS) {
      bandWord("LET GO!", C_BLACK, C_YELLOW);
      letGoShown = true;
    }
    delay(5);
    yield();
  }
  p.heldMs = lastOn - t0;
  if (!letGoShown || p.heldMs < TOO_QUICK_MS || n < 3) {
    repf("Press too quick (%lu ms, %d samples) - redo", (unsigned long)p.heldMs, n);
    return p;                     // ok = false
  }
  p.ok = true;
  p.rx = sx / n;
  p.ry = sy / n;
  repf("Press raw x=%ld y=%ld  held %lu ms  (%d samples)",
       p.rx, p.ry, (unsigned long)p.heldMs, n);
  bandClear();
  return p;
}

// Too quick -> clear redo message
void tooQuickMsg() {
  bandWord("TOO QUICK", C_WHITE, C_RED);
  footer("Hold until it says LET GO. Again.");
  delay(1500);
  bandClear();
}

// ---------------- Calibration ----------------
// Raw axis "a" feeds screen X, raw axis "b" feeds screen Y.
// swap = true when the chip's raw Y follows the screen's X.
struct Cal {
  uint16_t magic;
  uint8_t  swap;
  int16_t  aL, aR;   // raw "a" at screen x = CAL_IN and x = SCREEN_W-CAL_IN
  int16_t  bT, bB;   // raw "b" at screen y = CAL_IN and y = SCREEN_H-CAL_IN
};
#define CAL_IN 20
Cal cal = {0, 0, 0, 0, 0, 0};
bool calOk = false;

// Raw -> screen.  Returns false if no calibration yet.
bool toScreen(long rx, long ry, int& x, int& y) {
  if (!calOk) return false;
  long a = cal.swap ? ry : rx;
  long b = cal.swap ? rx : ry;
  x = CAL_IN + (int)((a - cal.aL) * (long)(SCREEN_W - 2 * CAL_IN) / (cal.aR - cal.aL));
  y = CAL_IN + (int)((b - cal.bT) * (long)(SCREEN_H - 2 * CAL_IN) / (cal.bB - cal.bT));
  return true;
}

// Build calibration from 4 corner presses: TL, TR, BL, BR (raw values)
// Returns false if the numbers make no sense (redo).
bool buildCal(const long rx[4], const long ry[4]) {
  // Moving left->right along the top: which raw axis changed more?
  long dxTop = labs(rx[1] - rx[0]) + labs(rx[3] - rx[2]);
  long dyTop = labs(ry[1] - ry[0]) + labs(ry[3] - ry[2]);
  Cal c;
  c.magic = CAL_MAGIC;
  c.swap = (dyTop > dxTop) ? 1 : 0;
  const long* A = c.swap ? ry : rx;   // follows screen X
  const long* B = c.swap ? rx : ry;   // follows screen Y
  c.aL = (A[0] + A[2]) / 2;           // left  = TL, BL
  c.aR = (A[1] + A[3]) / 2;           // right = TR, BR
  c.bT = (B[0] + B[1]) / 2;           // top   = TL, TR
  c.bB = (B[2] + B[3]) / 2;           // bottom= BL, BR
  repf("Cal: swap=%d  aL=%d aR=%d  bT=%d bB=%d", c.swap, c.aL, c.aR, c.bT, c.bB);
  if (abs(c.aR - c.aL) < 600 || abs(c.bB - c.bT) < 600) {
    rep("Cal REJECTED: corners too close together (taps landed wrong)");
    return false;
  }
  cal = c;
  calOk = true;
  return true;
}

void saveCal() {
  EEPROM.put(0, cal);
  bool ok = EEPROM.commit();
  repf("Calibration saved to EEPROM: %s", ok ? "OK" : "FAILED");
}

// Load the calibration saved by SquixTest (screen + touch test)
bool loadCal() {
  Cal c;
  EEPROM.get(0, c);
  if (c.magic == CAL_MAGIC && abs(c.aR - c.aL) >= 600 && abs(c.bB - c.bT) >= 600) {
    cal = c; calOk = true;
    repf("Touch calibration loaded (swap=%d)", c.swap);
    return true;
  }
  rep("No saved touch calibration - any press counts as a press");
  return false;
}
