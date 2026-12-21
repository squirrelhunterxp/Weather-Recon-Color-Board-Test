#pragma once
// =====================================================================
//  Helpers.h  -  small drawing + text helpers (copied from Weather Recon Color)
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define C_OLIVE  0x4AE5
#define C_LGREEN 0x9E6B

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return tft.color565(r, g, b); }

// wrap text into lines that fit, centered. returns the y under the last line
int centerWrap(const char* s, int y, uint8_t size, uint16_t fg, uint16_t bg, int maxLines = 3) {
  int maxCh = SCREEN_W / (6 * size);
  char line[42]; int lines = 0;
  const char* p = s;
  while (*p && lines < maxLines) {
    int len = strlen(p);
    int take = len;
    if (len > maxCh) {
      take = maxCh;
      while (take > 0 && p[take] != ' ') take--;
      if (take == 0) take = maxCh;
    }
    if (take > 41) take = 41;
    memcpy(line, p, take); line[take] = 0;
    centerText(line, y, size, fg, bg);
    y += textH(size) + 6;
    p += take; while (*p == ' ') p++;
    lines++;
  }
  return y;
}
// biggest size (2 or 1) that fits on one line
uint8_t fitSize(const char* s) { return textW(s, 2) <= SCREEN_W - 8 ? 2 : 1; }

void headerBar(const char* t) {
  tft.fillRect(0, 0, SCREEN_W, 24, C_OLIVE);
  centerText(t, 4, fitSize(t), C_WHITE, C_OLIVE);
}

// The town name, short enough for a size-2 line
static const char* const SHORT_FROM[] = { "SAINT ", "MOUNT ", "FORT ", "PORT ", "NORTH ", "SOUTH ", "EAST ", "WEST ",
                                          " STATION", " HEIGHTS", " SPRINGS", " CENTER", " JUNCTION", " BEACH" };
static const char* const SHORT_TO[]   = { "ST ", "MT ", "FT ", "PT ", "N ", "S ", "E ", "W ",
                                          " STA", " HTS", " SPGS", " CTR", " JCT", " BCH" };
static const char* const DROP_WORDS[] = { "CITY OF ", "TOWN OF ", "VILLAGE OF ", " TOWNSHIP", " VILLAGE", " CITY" };
void townHeader(const char* name, char* out, int n) {
  String s = name; s.toUpperCase();
  int maxCh = (SCREEN_W - 8) / 12;
  for (const char* d : DROP_WORDS) if ((int)s.length() > maxCh) s.replace(d, "");
  if ((int)s.length() > maxCh)
    for (size_t i = 0; i < sizeof(SHORT_FROM) / sizeof(SHORT_FROM[0]); i++) s.replace(SHORT_FROM[i], SHORT_TO[i]);
  s.trim();
  if ((int)s.length() > maxCh) { s = s.substring(0, maxCh - 1); s += "."; }
  strlcpy(out, s.c_str(), n);
}

void urlEnc(const char* in, char* out, size_t n) {
  static const char* hex = "0123456789ABCDEF";
  size_t o = 0;
  for (; *in && o + 4 < n; in++) {
    uint8_t c = (uint8_t)*in;
    if (isalnum(c) || c == '-' || c == '.' || c == '_') out[o++] = (char)c;
    else { out[o++] = '%'; out[o++] = hex[c >> 4]; out[o++] = hex[c & 15]; }
  }
  out[o] = 0;
}

// square wave on D0 for the optional buzzer (D0 has no hardware PWM)
void tone16(int hz, int ms) {
  if (hz <= 0) { delay(ms); return; }
  uint32_t half = 500000UL / hz, end = millis() + ms, last = millis();
  while ((int32_t)(millis() - end) < 0) {
    digitalWrite(BUZZER_PIN, HIGH); delayMicroseconds(half);
    digitalWrite(BUZZER_PIN, LOW);  delayMicroseconds(half);
    if (millis() - last > 20) { last = millis(); yield(); }
  }
  digitalWrite(BUZZER_PIN, LOW);
}

// ---------------- tap helper (setup screens) ----------------
// waits for one tap; returns true with x,y (any press counts if not calibrated)
bool readTap(int& x, int& y) {
  static bool was = false; static uint32_t downAt = 0; static TS_Point last;
  bool down = isTouched();
  if (down && !was) downAt = millis();
  if (down) last = ts.getPoint();
  bool tap = !down && was && millis() - downAt > 40;
  was = down;
  if (!tap) return false;
  x = SCREEN_W / 2; y = SCREEN_H / 2;
  if (calOk) toScreen(last.x, last.y, x, y);
  return true;
}

// Waits for a quick tap inside one of n buttons. Returns its number.
// (menus and result screens; the tests themselves use press-and-hold)
int waitTap(const Btn* b, int n) {
  int x, y;
  waitRelease();
  for (;;) {
    if (readTap(x, y)) {
      if (!calOk) return 0;                    // no touch setup yet: any tap = first button
      for (int i = 0; i < n; i++) if (inBtn(b[i], x, y)) return i;
    }
    delay(5);
    yield();
  }
}
