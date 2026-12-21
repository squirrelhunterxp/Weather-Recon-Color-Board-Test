#pragma once
// =====================================================================
//  State.h  -  test results + stress progress, kept in the board's flash
//  (EEPROM 64..127). Survives unplugging, RESET and deep sleep, so the
//  Results page shows every test you ran, and the stress test picks up
//  where it left off.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define ST_MAGIC 0x7E58
enum { R_NONE = 0, R_PASS = 1, R_FAIL = 2, R_SKIP = 3 };
enum { RUN_NONE = 0, RUN_WIFI_DEEP = 1, RUN_STRESS = 2 };   // what was running at a restart

#define SCR_N   4   // colors, backlight, touch, buzzer
#define WIFI_N  9
#define STR_N   5

struct TState {
  uint16_t magic;
  uint8_t  run;              // RUN_...
  uint8_t  scr[SCR_N];       // screen + touch results
  uint8_t  avgPx, worstPx, redos;
  uint8_t  wifi[WIFI_N];     // Wi-Fi test results
  int16_t  wifiVal[WIFI_N];  // main number of each Wi-Fi step (for the report)
  // stress test
  uint8_t  part;             // 0 = not started, 1..5 = part in progress, 9 = done
  uint8_t  phase;            // 0 = heads-up not done, 1 = running
  uint8_t  sres[STR_N];
  uint8_t  resetCount;
  uint8_t  inDl;             // part 1: 1 while a download is running
  uint8_t  ch;               // saved Wi-Fi channel (fast join)
  uint16_t dlCount;
  uint8_t  bssid[6];
  uint8_t  sum;
};
static_assert(sizeof(TState) <= 64, "TState must fit in EEPROM 64..127");
TState st;

uint8_t stSum() {
  uint8_t s = 0x5A;
  const uint8_t* p = (const uint8_t*)&st;
  for (size_t i = 0; i < offsetof(TState, sum); i++) s += p[i];
  return s;
}
void saveSt() { st.magic = ST_MAGIC; st.sum = stSum(); EEPROM.put(ST_ADDR, st); EEPROM.commit(); }
bool loadSt() {
  EEPROM.get(ST_ADDR, st);
  if (st.magic == ST_MAGIC && st.sum == stSum()) return true;
  memset(&st, 0, sizeof(st));
  saveSt();
  return false;
}
void clearStress() {
  st.part = 0; st.phase = 0; st.resetCount = 0; st.inDl = 0; st.dlCount = 0;
  memset(st.sres, 0, sizeof(st.sres));
}

const char* resWord(uint8_t r) { return r == R_PASS ? "PASS" : r == R_FAIL ? "FAIL" : r == R_SKIP ? "SKIP" : "--"; }
uint16_t resColor(uint8_t r) { return r == R_PASS ? C_GREEN : r == R_FAIL ? C_RED : C_GRAY; }

// "3 of 4 PASS" style summary of a result list. returns how many were run
int resCount(const uint8_t* r, int n, int& pass, int& fail) {
  int ran = 0; pass = fail = 0;
  for (int i = 0; i < n; i++) {
    if (r[i] == R_PASS) pass++;
    if (r[i] == R_FAIL) fail++;
    if (r[i] != R_NONE) ran++;
  }
  return ran;
}

// After the phone setup the board restarts. This note (in the chip's RTC
// memory, gone after unplugging) says which test to go straight into.
#define RTC_NEXT_MAGIC 0xA5E70000UL
enum { NEXT_NONE = 0, NEXT_WIFI = 1, NEXT_STRESS = 2 };
uint8_t setupFor = NEXT_WIFI;           // set before runSetup()
void rtcNextWrite(uint8_t what) {
  uint32_t v = what ? (RTC_NEXT_MAGIC | what) : 0;
  ESP.rtcUserMemoryWrite(32, &v, sizeof(v));
}
uint8_t rtcNextTake() {
  uint32_t v = 0;
  ESP.rtcUserMemoryRead(32, &v, sizeof(v));
  rtcNextWrite(0);
  return (v & 0xFFFF0000UL) == RTC_NEXT_MAGIC ? (uint8_t)(v & 0xFF) : NEXT_NONE;
}
// used by Setup.h when the phone setup ends
void setupRestart(bool saved) {
  rtcNextWrite(saved ? setupFor : NEXT_NONE);
  delay(100);
  ESP.restart();
}
