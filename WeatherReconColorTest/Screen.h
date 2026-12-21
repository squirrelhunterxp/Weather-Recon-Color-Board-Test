#pragma once
// =====================================================================
//  Screen.h  -  drawing helpers: big words, banners, buttons, counts
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

// Colors (RGB565)
#define C_BLACK   0x0000
#define C_WHITE   0xFFFF
#define C_RED     0xF800
#define C_GREEN   0x07E0
#define C_BLUE    0x001F
#define C_YELLOW  0xFFE0
#define C_ORANGE  0xFD20
#define C_GRAY    0x8410
#define C_DKGRAY  0x2104
#define C_CAMO    0x4A65   // Woodland-ish olive for headers

// Text width/height for the built-in font at a given size
int textW(const char* s, uint8_t size) { return strlen(s) * 6 * size; }
int textH(uint8_t size) { return 8 * size; }

// Centered text on one line at y
void centerText(const char* s, int y, uint8_t size, uint16_t fg, uint16_t bg) {
  tft.setTextSize(size);
  tft.setTextColor(fg, bg);
  int x = (SCREEN_W - textW(s, size)) / 2;
  if (x < 0) x = 0;
  tft.setCursor(x, y);
  tft.print(s);
}

// Top header bar: test name + which part
void header(const char* part) {
  tft.fillRect(0, 0, SCREEN_W, 22, C_CAMO);
  centerText(part, 4, 2, C_WHITE, C_CAMO);
}

// Bottom count line, e.g. "corner 2 of 4"
void footer(const char* s) {
  tft.fillRect(0, SCREEN_H - 20, SCREEN_W, 20, C_DKGRAY);
  centerText(s, SCREEN_H - 16, 1, C_WHITE, C_DKGRAY);
}

// The middle band where HANDS OFF / READY / GO / LET GO! show up
#define BAND_Y 132
#define BAND_H 56
void bandWord(const char* s, uint16_t fg, uint16_t bg) {
  tft.fillRect(0, BAND_Y, SCREEN_W, BAND_H, bg);
  uint8_t size = (textW(s, 4) <= SCREEN_W - 8) ? 4 : 3;
  centerText(s, BAND_Y + (BAND_H - textH(size)) / 2, size, fg, bg);
}
void bandClear() { tft.fillRect(0, BAND_Y, SCREEN_W, BAND_H, C_BLACK); }

// Small instruction line (status) that sits between targets
#define STATUS_Y 214
void statusLine(const char* s, uint16_t fg = C_WHITE) {
  tft.fillRect(0, STATUS_Y, SCREEN_W, 18, C_BLACK);
  centerText(s, STATUS_Y + 2, 1, fg, C_BLACK);
}

// Crosshair target
void drawCross(int x, int y, uint16_t c) {
  tft.drawFastHLine(x - 12, y, 25, c);
  tft.drawFastVLine(x, y - 12, 25, c);
  tft.drawCircle(x, y, 7, c);
}

// Progress bar (countdowns)
void progressBar(int y, int h, float frac, uint16_t c) {
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  tft.drawRect(10, y, SCREEN_W - 20, h, C_WHITE);
  int w = (int)((SCREEN_W - 22) * frac);
  tft.fillRect(11, y + 1, w, h - 2, c);
  tft.fillRect(11 + w, y + 1, (SCREEN_W - 22) - w, h - 2, C_BLACK);
}

// Big button box
struct Btn { int x, y, w, h; };
void drawBtn(const Btn& b, const char* label, uint16_t bg, uint16_t fg) {
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 8, bg);
  tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, C_WHITE);
  uint8_t size = (textW(label, 3) <= b.w - 8) ? 3 : (textW(label, 2) <= b.w - 8) ? 2 : 1;
  tft.setTextSize(size);
  tft.setTextColor(fg, bg);
  tft.setCursor(b.x + (b.w - textW(label, size)) / 2, b.y + (b.h - textH(size)) / 2);
  tft.print(label);
}
bool inBtn(const Btn& b, int x, int y) {
  return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

// Up-arrow so he knows which way to hold it
void upArrow(int cx, int top, uint16_t c) {
  tft.fillTriangle(cx, top, cx - 18, top + 26, cx + 18, top + 26, c);
  tft.fillRect(cx - 6, top + 26, 12, 20, c);
}
