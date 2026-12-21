#pragma once
// =====================================================================
//  Net.h  -  join the saved Wi-Fi, weather download, radio off
//  (shared by the Wi-Fi test and the stress test)
//  Weather: Open-Meteo (free, no key), the same source Weather Recon Color uses.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

const char* whyFail(wl_status_t s) {
  switch (s) {
    case WL_NO_SSID_AVAIL:  return "network not found";
    case WL_CONNECT_FAILED: return "router said no";
    case WL_WRONG_PASSWORD: return "wrong password";
    case WL_DISCONNECTED:   return "no answer";
    default:                return "timed out";
  }
}

// Join the Wi-Fi from setup. fast = use the saved channel + router ID.
// bar = draw a progress bar while waiting. Returns ms taken, or -1.
long joinWiFi(bool fast = false, bool bar = false) {
  WiFi.persistent(false);
  WiFi.forceSleepWake();
  delay(1);
  WiFi.mode(WIFI_STA);
  if (!cfg.ssid[0]) { rep("  Wi-Fi: not set up"); return -1; }
  bool useFast = fast && st.ch > 0;
  const char* pw = cfg.pass[0] ? cfg.pass : nullptr;
  uint32_t t0 = millis();
  if (useFast) WiFi.begin(cfg.ssid, pw, st.ch, st.bssid);
  else WiFi.begin(cfg.ssid, pw);
  int n = 0;
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < CONNECT_TIMEOUT_MS) {
    delay(100); yield();
    if (bar && ++n % 5 == 0) progressBar(SCREEN_H - 40, 12, (float)(millis() - t0) / CONNECT_TIMEOUT_MS, C_YELLOW);
  }
  if (bar) tft.fillRect(0, SCREEN_H - 40, SCREEN_W, 14, C_BLACK);
  if (WiFi.status() != WL_CONNECTED) {
    repf("  Wi-Fi join failed (%s join): %s", useFast ? "fast" : "normal", whyFail(WiFi.status()));
    if (useFast) { st.ch = 0; return joinWiFi(false, bar); }   // saved details went stale
    return -1;
  }
  long ms = millis() - t0;
  if (st.ch != WiFi.channel() || memcmp(st.bssid, WiFi.BSSID(), 6)) {
    st.ch = WiFi.channel();
    memcpy(st.bssid, WiFi.BSSID(), 6);
    saveSt();
  }
  repf("  Wi-Fi joined in %ld ms (%s join), %d dBm, IP %s", ms, useFast ? "fast" : "normal",
       WiFi.RSSI(), WiFi.localIP().toString().c_str());
  return ms;
}

void radioOff() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();
  delay(1);
}

// ---------------- weather ----------------
float wxTemp = 0, wxHum = 0, wxWind = 0, wxGust = 0;
int wxCode = -1;
const char* tUnit() { return cfg.metric ? "C" : "F"; }
const char* wUnit() { return cfg.metric ? "km/h" : "mph"; }

const char* wxText(int c) {
  if (c == 0) return "Clear";         if (c == 1) return "Mostly clear";
  if (c == 2) return "Partly cloudy"; if (c == 3) return "Cloudy";
  if (c == 45 || c == 48) return "Fog";
  if (c >= 51 && c <= 57) return "Drizzle";
  if (c >= 61 && c <= 67) return "Rain";
  if (c >= 71 && c <= 77) return "Snow";
  if (c >= 80 && c <= 82) return "Rain showers";
  if (c >= 85 && c <= 86) return "Snow showers";
  if (c >= 95) return "Thunderstorm";
  return "?";
}

bool readNum(Stream& s, const char* key, float& out) {
  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  if (!s.find(pat)) return false;
  out = s.parseFloat();
  return true;
}

// HTTPS download of the current weather for the saved town
bool getWeather() {
  char url[360];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,wind_gusts_10m"
    "&temperature_unit=%s&wind_speed_unit=%s&timezone=auto",
    cfg.lat, cfg.lon, cfg.metric ? "celsius" : "fahrenheit", cfg.metric ? "kmh" : "mph");
  BearSSL::WiFiClientSecure sc;
  sc.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);            // no chunks, simple stream
  http.setTimeout(10000);
  if (!http.begin(sc, url)) { rep("  Weather: begin failed"); return false; }
  http.setUserAgent(NET_UA);
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    Stream& s = http.getStream();
    float c2 = -1;
    if (s.find("\"current\":{") &&
        readNum(s, "temperature_2m", wxTemp) &&
        readNum(s, "relative_humidity_2m", wxHum) &&
        readNum(s, "weather_code", c2) &&
        readNum(s, "wind_speed_10m", wxWind) &&
        readNum(s, "wind_gusts_10m", wxGust)) { wxCode = (int)c2; ok = true; }
    else rep("  Weather: could not read the answer");
  }
  http.end();
  repf("  Weather: answer %d, %s %.1f %s  (free RAM %u, biggest block %u)",
       code, ok ? "OK" : "FAIL", wxTemp, tUnit(), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
  return ok;
}
