#pragma once
// =====================================================================
//  Settings.h  -  the Wi-Fi + town setup (board flash, EEPROM area 128..)
//  EXACT same layout as Weather Recon Color v1.0: set up once here and
//  Weather Recon Color starts already set up (and the other way round).
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define CFG_ADDR  128
#define CFG_MAGIC 0x57C1

enum { ACT_BIKE = 0, ACT_WALK, ACT_RUN, ACT_ANY };
static const int8_t  ACT_TMIN[4] = { 55, 40, 45, 45 };
static const int8_t  ACT_TMAX[4] = { 80, 85, 75, 85 };
static const uint8_t ACT_GUST[4] = { 25, 30, 25, 30 };
static const uint8_t ACT_HRS[4]  = { 2, 1, 1, 1 };
static const char* const ACT_NAME[4]  = { "Bike ride", "Walk", "Run", "Any time outside" };
static const char* const ACT_TITLE[4] = { "RIDE", "WALK", "RUN", "OUTSIDE" };
static const char* const ACT_WORD[4]  = { "RIDE", "WALK", "RUN", "GO OUT" };

struct Cfg {
  uint16_t magic;
  uint8_t  ok;              // 1 = set up
  char ssid[33];
  char pass[65];
  char town[40];
  char state[32];
  char cc[4];               // country code, "US" gets NWS alerts
  char tz[48];              // clock rule, e.g. EST5EDT,M3.2.0,M11.1.0
  char tzName[40];          // e.g. America/New_York
  float lat, lon;
  uint8_t act;              // ACT_BIKE..ACT_ANY
  int8_t  tMin, tMax;       // F: green starts at tMin, red "too hot" line at tMax
  uint8_t gust;             // mph: gusts at or over this = red bar
  uint8_t hours;            // outside window must last this long
  uint8_t metric;           // 1 = C and km/h
  uint8_t h24;              // 1 = 24 hour clock
  uint8_t drum;             // 1 = Fort Drum post status on
  uint8_t days;             // forecast page: 3 or 5 days
  uint8_t sound;            // 1 = beeps on a buzzer on D0 (Sound.h); OFF to start
};
Cfg cfg;

void cfgActDefaults(Cfg& c, uint8_t a) {
  if (a > ACT_ANY) a = ACT_BIKE;
  c.act = a; c.tMin = ACT_TMIN[a]; c.tMax = ACT_TMAX[a]; c.gust = ACT_GUST[a]; c.hours = ACT_HRS[a];
}
void cfgDefaults(Cfg& c) {
  memset(&c, 0, sizeof(c));
  c.magic = CFG_MAGIC;
  cfgActDefaults(c, ACT_BIKE);
  strcpy(c.tz, "UTC0");
  c.days = 5;
}
void loadCfg() {
  EEPROM.get(CFG_ADDR, cfg);
  if (cfg.magic != CFG_MAGIC) cfgDefaults(cfg);
  cfg.ssid[32] = cfg.pass[64] = cfg.town[39] = cfg.state[31] = cfg.cc[3] = cfg.tz[47] = cfg.tzName[39] = 0;
  if (!cfg.tz[0]) strcpy(cfg.tz, "UTC0");
  if (cfg.act > ACT_ANY) cfgActDefaults(cfg, ACT_BIKE);
  if (cfg.hours < 1) cfg.hours = 1;
  if (cfg.days != 3 && cfg.days != 5) cfg.days = 5;
  if (cfg.sound > 1) cfg.sound = 0;
  if (cfg.tMax <= cfg.tMin) cfg.tMax = cfg.tMin + 10;
}
void saveCfg() { cfg.magic = CFG_MAGIC; EEPROM.put(CFG_ADDR, cfg); EEPROM.commit(); }
// Settings > Reset to default: forget Wi-Fi, town and settings (touch calibration is kept)
void resetCfg() {
  for (int i = CFG_ADDR; i < EEPROM_BYTES; i++) EEPROM.write(i, 0xFF);
  EEPROM.commit();
}
bool isUS() { return !strcmp(cfg.cc, "US") || !strcmp(cfg.cc, "PR") || !strcmp(cfg.cc, "GU") || !strcmp(cfg.cc, "VI"); }
