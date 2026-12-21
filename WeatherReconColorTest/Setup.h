#pragma once
// =====================================================================
//  Setup.h  -  Wi-Fi + town setup from a phone, no code editing.
//  Same setup as Weather Recon Color v1.0 (copied, saved in the same place).
//   1. (touch is set up by the SCREEN + TOUCH test)
//   2. SETUP SCREEN: the board makes its own Wi-Fi "WeatherRecon-Setup".
//      Scan QR 1 to join it, QR 2 (or 192.168.4.1) opens the setup page.
//   3. PHONE PAGE: your Wi-Fi + password, town or ZIP, outside activity,
//      F/C, 12/24 hour clock, Fort Drum switch.
//   4. The board joins your Wi-Fi, finds the town: IS THIS RIGHT?
//      Tap YES or NEXT MATCH on the screen.
//   5. Saved. Time zone comes from the town. The board restarts and
//      goes straight into the test it was set up for.
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

// ---------------- 2. setup screen + phone page ----------------
struct Place { char name[40]; char state[32]; char country[24]; char cc[4]; float lat, lon; };
Place places[5];
int nPlaces = 0, pickIdx = 0;
Cfg draft;                            // what the page typed, saved only after YES
String sTown, sMsg;
enum { SS_FORM, SS_CONNECT, SS_CONFIRM };
int sStage = SS_FORM;
ESP8266WebServer* web = nullptr;
DNSServer* dns = nullptr;
bool portalUp = false;

void portalPump() { if (portalUp) { dns->processNextRequest(); web->handleClient(); } yield(); }

void drawQR(const uint8_t* rows, int n, int bpr, int x, int y, int px) {
  int q = 2 * px;                     // white edge (quiet zone)
  tft.fillRect(x - q, y - q, n * px + 2 * q, n * px + 2 * q, C_WHITE);
  for (int r = 0; r < n; r++)
    for (int c = 0; c < n; c++)
      if (pgm_read_byte(rows + r * bpr + c / 8) & (0x80 >> (c % 8))) tft.fillRect(x + c * px, y + r * px, px, px, C_BLACK);
}

const Btn B_CANCEL = {50, 272, 140, 36};
void drawSetupQR() {
  tft.fillScreen(C_BLACK);
  headerBar("WEATHER SETUP");
  tft.setTextSize(1); tft.setTextColor(C_YELLOW, C_BLACK);
  tft.setCursor(24, 32); tft.print("1 JOIN WI-FI");
  tft.setCursor(146, 32); tft.print("2 OPEN PAGE");
  drawQR(&QR_WIFI[0][0], QR_WIFI_N, sizeof(QR_WIFI[0]), 60 - QR_WIFI_N * 3 / 2, 50, 3);
  drawQR(&QR_PAGE[0][0], QR_PAGE_N, sizeof(QR_PAGE[0]), 180 - QR_PAGE_N * 3 / 2, 56, 3);
  centerText("1. Join this Wi-Fi:", 158, 1, C_GRAY, C_BLACK);
  centerText(SETUP_AP_NAME, 170, 2, C_WHITE, C_BLACK);
  centerText("2. Open this page:", 194, 1, C_GRAY, C_BLACK);
  centerText("192.168.4.1", 206, 2, C_WHITE, C_BLACK);
  centerText("Then type your Wi-Fi and town.", 232, 1, C_WHITE, C_BLACK);
  centerText("Phone, tablet or laptop.", 246, 1, C_GRAY, C_BLACK);
  if (cfg.ok) drawBtn(B_CANCEL, "CANCEL", C_DKGRAY, C_WHITE);
}

void setupMsg(const char* a, const char* b) {
  tft.fillScreen(C_BLACK);
  headerBar("WEATHER SETUP");
  int y = centerWrap(a, 110, 2, C_YELLOW, C_BLACK, 3);
  centerWrap(b, y + 10, 2, C_WHITE, C_BLACK, 3);
}

const Btn B_YES  = {10, 206, 105, 58};
const Btn B_NEXT = {125, 206, 105, 58};
const Btn B_OVER = {50, 274, 140, 32};
void drawConfirm() {
  tft.fillScreen(C_BLACK);
  headerBar("IS THIS RIGHT?");
  const Place& p = places[pickIdx];
  char h[40]; townHeader(p.name, h, sizeof(h));
  centerText(h, 48, textW(h, 3) <= SCREEN_W - 8 ? 3 : 2, C_WHITE, C_BLACK);
  centerWrap(p.state, 90, 2, C_LGREEN, C_BLACK, 2);
  centerText(p.country, 140, fitSize(p.country), C_GRAY, C_BLACK);
  char b[16]; snprintf(b, sizeof(b), "%d of %d", pickIdx + 1, nPlaces);
  centerText(b, 172, 1, C_GRAY, C_BLACK);
  drawBtn(B_YES, "YES", rgb(48, 160, 64), C_WHITE);
  if (nPlaces > 1) {                                 // NEXT on top, MATCH under it
    tft.fillRoundRect(B_NEXT.x, B_NEXT.y, B_NEXT.w, B_NEXT.h, 8, C_DKGRAY);
    tft.drawRoundRect(B_NEXT.x, B_NEXT.y, B_NEXT.w, B_NEXT.h, 8, C_WHITE);
    tft.setTextColor(C_WHITE, C_DKGRAY);
    tft.setTextSize(3); tft.setCursor(B_NEXT.x + (B_NEXT.w - textW("NEXT", 3)) / 2, B_NEXT.y + 8); tft.print("NEXT");
    tft.setTextSize(2); tft.setCursor(B_NEXT.x + (B_NEXT.w - textW("MATCH", 2)) / 2, B_NEXT.y + 36); tft.print("MATCH");
  } else drawBtn(B_NEXT, "NO", C_DKGRAY, C_WHITE);
  drawBtn(B_OVER, "START OVER", C_BLACK, C_GRAY);
}

String htmlEsc(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (char c : s) { if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '&') o += "&amp;"; else if (c == '"') o += "&quot;"; else o += c; }
  return o;
}

// one row of big tap buttons that fills a hidden box (no dropdowns on phones)
void btnRow(String& page, const char* id, int sel, const char* const* names, int n) {
  page += "<input type=hidden name="; page += id; page += " id="; page += id; page += " value="; page += sel; page += ">";
  for (int i = 0; i < n; i++) {
    page += "<button type=button class=\"net"; if (i == sel) page += " on";
    page += "\" id="; page += id; page += i; page += " onclick=\"pk('"; page += id; page += "',"; page += i; page += ","; page += n; page += ")\">";
    page += names[i]; page += "</button>";
  }
}

void handleRoot() {
  String nets;
  int n = WiFi.scanComplete();
  for (int i = 0; i < n && i < 12; i++) {
    String s = WiFi.SSID(i);
    if (!s.length() || s == SETUP_AP_NAME || nets.indexOf(">" + htmlEsc(s) + "<") >= 0) continue;
    nets += "<button type=button class=net onclick=\"document.getElementById('s').value=this.innerText\">" + htmlEsc(s) + "</button>";
  }
  if (n == WIFI_SCAN_FAILED || n == -2) WiFi.scanNetworks(true);
  const Cfg& c = draft;
  String town = c.town; if (c.state[0]) { town += " "; town += c.state; }
  String page;
  page.reserve(4600);
  page += F("<!doctype html><html><head><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Weather setup</title><style>body{font-family:sans-serif;margin:16px;background:#f4f3ee;color:#111;max-width:520px}"
    "h1{font-size:22px;margin:0 0 8px}h2{font-size:19px;margin:22px 0 0;border-top:2px solid #111;padding-top:12px}"
    "label{display:block;font-weight:bold;margin:14px 0 4px}"
    "input{width:100%;font-size:20px;padding:10px;box-sizing:border-box;border:2px solid #111;border-radius:6px;background:#fff}"
    ".net{font-size:18px;padding:12px 14px;margin:4px 4px 0 0;border:2px solid #111;border-radius:6px;background:#fff}"
    ".on{background:#111;color:#fff}"
    ".chk{display:flex;align-items:center;gap:10px;font-weight:bold;margin-top:12px}.chk input{width:28px;height:28px}"
    ".go{width:100%;font-size:22px;padding:14px;margin-top:22px;background:#111;color:#fff;border:0;border-radius:8px}"
    ".msg{background:#b00;color:#fff;padding:10px;border-radius:6px;margin:8px 0}small{color:#555}</style></head><body>"
    "<h1>Weather Recon Color setup</h1>");
  if (sMsg.length()) page += "<div class=msg>" + htmlEsc(sMsg) + "</div>";
  page += F("<form method=post action=/save><label>Your Wi-Fi (tap one or type it)</label>");
  page += nets.length() ? nets : String(F("<small>Looking for networks... reload in a few seconds.</small>"));
  page += "<input id=s name=s required autocomplete=off placeholder='Wi-Fi name' value=\"" + htmlEsc(c.ssid) + "\">";
  page += F("<label>Wi-Fi password</label><input name=p type=password placeholder='");
  page += cfg.ok ? F("blank = keep the saved one") : F("blank if none");
  page += "'><label>Your town or ZIP</label><input name=t required placeholder='Springfield IL  or  62701' value=\"" + htmlEsc(town) + "\">";
  page += F("<small>Add the state for towns with the same name (Springfield IL). Outside the US: town name only.</small>"
            "<h2>The bird bar</h2><small>Green = good weather for you. Picks the green zone, the too-hot line and the gust limit.</small>"
            "<label>What do you do outside? (tap one)</label>");
  btnRow(page, "a", c.act, ACT_NAME, 4);
  static const char* const UN[2] = { "&deg;F and mph", "&deg;C and km/h" };
  static const char* const CK[2] = { "12 hour (4:25p)", "24 hour (1625)" };
  page += F("<h2>Screen</h2><label>Units</label>");
  btnRow(page, "u", c.metric ? 1 : 0, UN, 2);
  page += F("<label>Clock</label>");
  btnRow(page, "k", c.h24 ? 1 : 0, CK, 2);
  static const char* const DY[2] = { "3-day forecast", "5-day forecast" };
  page += F("<label>Forecast page</label>");
  btnRow(page, "f", c.days == 3 ? 0 : 1, DY, 2);
  page += F("<label class=chk><input type=checkbox name=d value=1");
  if (c.drum) page += F(" checked");
  page += F(">Fort Drum, NY post status</label><small>Only useful near Fort Drum. Leave it off anywhere else.</small>"
            "<button class=go>Save to board</button></form>"
            "<p><small>2.4 GHz Wi-Fi only. The board can't use 5 GHz.</small></p><script>"
            "function pk(id,n,m){document.getElementById(id).value=n;for(var i=0;i<m;i++)"
            "document.getElementById(id+i).className='net'+(i==n?' on':'');}"
            "</script></body></html>");
  web->send(200, "text/html", page);
}

int argInt(const char* k, int dflt, int lo, int hi) {
  if (!web->hasArg(k) || !web->arg(k).length()) return dflt;
  int v = web->arg(k).toInt();
  return v < lo ? lo : (v > hi ? hi : v);
}

void handleSave() {
  String s = web->arg("s"), p = web->arg("p");
  s.trim();
  strlcpy(draft.ssid, s.c_str(), sizeof(draft.ssid));
  if (p.length() || !cfg.ok || strcmp(cfg.ssid, draft.ssid)) strlcpy(draft.pass, p.c_str(), sizeof(draft.pass));
  sTown = web->arg("t"); sTown.trim();
  cfgActDefaults(draft, (uint8_t)argInt("a", ACT_BIKE, 0, ACT_ANY));
  draft.metric = argInt("u", 0, 0, 1);
  draft.h24 = argInt("k", 0, 0, 1);
  draft.days = argInt("f", 1, 0, 1) ? 5 : 3;
  draft.drum = web->hasArg("d") ? 1 : 0;
  web->send(200, "text/html",
    F("<!doctype html><html><head><meta name=viewport content='width=device-width,initial-scale=1'></head>"
      "<body style='font-family:sans-serif;margin:16px;font-size:20px;background:#f4f3ee'>"
      "<h2>Saved. Look at the board.</h2><p>It joins your Wi-Fi and finds your town (about 20 seconds).</p>"
      "<p>The board asks <b>IS THIS RIGHT?</b><br>Tap YES or NEXT MATCH on its screen.</p>"
      "<p>If it can't join, the setup screen comes back. Join WeatherRecon-Setup again and reload this page: "
      "it will say what went wrong.</p></body></html>"));
  sStage = SS_CONNECT;
}

void handleRedirect() {
  web->sendHeader("Location", "http://192.168.4.1/", true);
  web->send(302, "text/plain", "");
}

void startPortal() {
  if (!web) { web = new ESP8266WebServer(80); dns = new DNSServer(); }
  WiFi.forceSleepWake();             // the tests may have switched the radio off
  delay(1);
  WiFi.disconnect(true);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SETUP_AP_NAME);
  delay(200);
  dns->start(53, "*", WiFi.softAPIP());
  if (!portalUp) {
    web->on("/", HTTP_GET, handleRoot);
    web->on("/save", HTTP_POST, handleSave);
    web->onNotFound(handleRedirect);
  }
  web->begin();
  WiFi.scanNetworks(true);
  portalUp = true;
  rep("Setup Wi-Fi " SETUP_AP_NAME " is up, page at 192.168.4.1");
}

void stopPortal() {
  if (!portalUp) return;
  web->stop(); dns->stop();
  WiFi.softAPdisconnect(true);
  portalUp = false;
}

// ---------------- 4. town lookup ----------------
bool getJsonUrl(const String& url, JsonDocument& doc, JsonDocument& filter) {
  bool sec = url.startsWith("https");
  WiFiClient plain;
  BearSSL::WiFiClientSecure tls; tls.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  if (!(sec ? http.begin(tls, url) : http.begin(plain, url))) return false;
  http.setUserAgent(NET_UA);
  int code = http.GET();
  if (code != 200) { repf("Lookup: %s said %d", url.c_str(), code); http.end(); return false; }
  DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (e) repf("Lookup: JSON %s", e.c_str());
  return !e;
}

static const char STATES[] PROGMEM = "AL,Alabama\nAK,Alaska\nAZ,Arizona\nAR,Arkansas\nCA,California\nCO,Colorado\nCT,Connecticut\nDE,Delaware\nFL,Florida\nGA,Georgia\nHI,Hawaii\nID,Idaho\nIL,Illinois\nIN,Indiana\nIA,Iowa\nKS,Kansas\nKY,Kentucky\nLA,Louisiana\nME,Maine\nMD,Maryland\nMA,Massachusetts\nMI,Michigan\nMN,Minnesota\nMS,Mississippi\nMO,Missouri\nMT,Montana\nNE,Nebraska\nNV,Nevada\nNH,New Hampshire\nNJ,New Jersey\nNM,New Mexico\nNY,New York\nNC,North Carolina\nND,North Dakota\nOH,Ohio\nOK,Oklahoma\nOR,Oregon\nPA,Pennsylvania\nRI,Rhode Island\nSC,South Carolina\nSD,South Dakota\nTN,Tennessee\nTX,Texas\nUT,Utah\nVT,Vermont\nVA,Virginia\nWA,Washington\nWV,West Virginia\nWI,Wisconsin\nWY,Wyoming\nDC,District of Columbia\nPR,Puerto Rico\n";   // "AB,Full name" lines (kept in flash)
// state i -> abbreviation and full name (false when i is past the end)
bool stateAt(int i, char* ab, char* full, int n) {
  const char* p = STATES; int row = 0;
  while (pgm_read_byte(p)) {
    char line[40]; int k = 0; char c;
    while ((c = pgm_read_byte(p++)) && c != '\n') if (k < 39) line[k++] = c;
    line[k] = 0;
    if (row++ == i) { char* cm = strchr(line, ','); if (!cm) return false; *cm = 0; strlcpy(ab, line, 3); strlcpy(full, cm + 1, n); return true; }
    if (!c) break;
  }
  return false;
}

// "62701" = US ZIP; "Springfield IL" / "Springfield, Illinois" = name search, that state first
void findTown(const String& in) {
  nPlaces = 0; pickIdx = 0;
  String t = in; t.trim();
  bool zip = t.length() == 5;
  for (char c : t) if (!isdigit((uint8_t)c)) zip = false;
  if (zip) {
    JsonDocument f, doc;
    f["places"][0]["place name"] = true; f["places"][0]["state"] = true;
    f["places"][0]["latitude"] = true; f["places"][0]["longitude"] = true;
    if (!getJsonUrl("http://api.zippopotam.us/us/" + t, doc, f)) return;
    for (JsonObject p : doc["places"].as<JsonArray>()) {
      if (nPlaces >= 5) break;
      Place& q = places[nPlaces++];
      strlcpy(q.name, p["place name"] | "?", sizeof(q.name));
      strlcpy(q.state, p["state"] | "", sizeof(q.state));
      strlcpy(q.country, "United States", sizeof(q.country));
      strlcpy(q.cc, "US", sizeof(q.cc));
      q.lat = String((const char*)(p["latitude"] | "0")).toFloat();
      q.lon = String((const char*)(p["longitude"] | "0")).toFloat();
    }
    return;
  }
  String name = t, want = "";
  t.replace(",", " "); t.trim();
  String tu = t; tu.toUpperCase();
  int best = -1, bestLen = 0;                         // longest full name wins (West Virginia, not Virginia)
  char ab[3], fn[24];
  for (int i = 0; stateAt(i, ab, fn, sizeof(fn)); i++) {
    String full = String(" ") + fn; full.toUpperCase();
    if (tu.endsWith(full) && (int)full.length() > bestLen) { best = i; bestLen = full.length(); }
  }
  if (best < 0)
    for (int i = 0; stateAt(i, ab, fn, sizeof(fn)); i++)
      if (tu.endsWith(String(" ") + ab)) { best = i; bestLen = 3; break; }
  if (best >= 0) { stateAt(best, ab, fn, sizeof(fn)); name = t.substring(0, t.length() - bestLen); want = fn; }
  name.trim();
  char enc[100]; urlEnc(name.c_str(), enc, sizeof(enc));
  JsonDocument f, doc;
  f["results"][0]["name"] = true; f["results"][0]["admin1"] = true; f["results"][0]["country"] = true;
  f["results"][0]["country_code"] = true; f["results"][0]["latitude"] = true; f["results"][0]["longitude"] = true;
  String q = String("geocoding-api.open-meteo.com/v1/search?count=10&language=en&format=json&name=") + enc;
  if (!getJsonUrl("http://" + q, doc, f) && !getJsonUrl("https://" + q, doc, f)) return;
  JsonArray res = doc["results"];
  for (int pass = 0; pass < 3 && nPlaces < 5; pass++) {    // wanted state, rest of US, everywhere else
    for (JsonObject r : res) {
      if (nPlaces >= 5) break;
      String st = r["admin1"] | "", cc = r["country_code"] | "";
      bool inState = want.length() && st.equalsIgnoreCase(want);
      bool us = cc == "US";
      if ((pass == 0 && !inState) || (pass == 1 && (inState || !us)) || (pass == 2 && us)) continue;
      if (pass == 0 && !want.length()) continue;
      Place& p = places[nPlaces++];
      strlcpy(p.name, r["name"] | "?", sizeof(p.name));
      strlcpy(p.state, st.c_str(), sizeof(p.state));
      strlcpy(p.country, r["country"] | "", sizeof(p.country));
      strlcpy(p.cc, cc.c_str(), sizeof(p.cc));
      p.lat = r["latitude"] | 0.0f; p.lon = r["longitude"] | 0.0f;
    }
  }
}

// Open-Meteo zone name (America/Chicago) -> the clock's rule string. Not in the list = fixed offset.
static const char TZ_TABLE[] PROGMEM =
  "America/Indiana/Knox|CST6CDT,M3.2.0,M11.1.0\nAmerica/Indiana/Tell_City|CST6CDT,M3.2.0,M11.1.0\nAmerica/New_York|EST5EDT,M3.2.0,M11.1.0\nAmerica/Detroit|EST5EDT,M3.2.0,M11.1.0\nAmerica/Indiana/|EST5EDT,M3.2.0,M11.1.0\nAmerica/Kentucky/|EST5EDT,M3.2.0,M11.1.0\nAmerica/Toronto|EST5EDT,M3.2.0,M11.1.0\nAmerica/Chicago|CST6CDT,M3.2.0,M11.1.0\nAmerica/Menominee|CST6CDT,M3.2.0,M11.1.0\nAmerica/North_Dakota/|CST6CDT,M3.2.0,M11.1.0\nAmerica/Winnipeg|CST6CDT,M3.2.0,M11.1.0\nAmerica/Denver|MST7MDT,M3.2.0,M11.1.0\nAmerica/Boise|MST7MDT,M3.2.0,M11.1.0\nAmerica/Edmonton|MST7MDT,M3.2.0,M11.1.0\nAmerica/Phoenix|MST7\nAmerica/Los_Angeles|PST8PDT,M3.2.0,M11.1.0\nAmerica/Vancouver|PST8PDT,M3.2.0,M11.1.0\nAmerica/Anchorage|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Juneau|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Sitka|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Nome|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Yakutat|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Metlakatla|AKST9AKDT,M3.2.0,M11.1.0\nAmerica/Adak|HST10HDT,M3.2.0,M11.1.0\nPacific/Honolulu|HST10\nAmerica/Puerto_Rico|AST4\nAmerica/St_Thomas|AST4\nPacific/Guam|ChST-10\nAmerica/Halifax|AST4ADT,M3.2.0,M11.1.0\nAmerica/St_Johns|NST3:30NDT,M3.2.0,M11.1.0\nAmerica/Regina|CST6\nEurope/London|GMT0BST,M3.5.0/1,M10.5.0\nEurope/Dublin|IST-1GMT0,M10.5.0,M3.5.0/1\nEurope/Lisbon|WET0WEST,M3.5.0/1,M10.5.0\nEurope/Helsinki|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Athens|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Bucharest|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Kyiv|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Kiev|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Sofia|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Riga|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Vilnius|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/Tallinn|EET-2EEST,M3.5.0/3,M10.5.0/4\nEurope/|CET-1CEST,M3.5.0,M10.5.0/3\nAustralia/Sydney|AEST-10AEDT,M10.1.0,M4.1.0/3\nAustralia/Melbourne|AEST-10AEDT,M10.1.0,M4.1.0/3\nAustralia/Brisbane|AEST-10\nAustralia/Adelaide|ACST-9:30ACDT,M10.1.0,M4.1.0/3\nAustralia/Perth|AWST-8\nPacific/Auckland|NZST-12NZDT,M9.5.0,M4.1.0/3\n";
void tzFromName(const char* name, long offsetSec, char* out, size_t n) {

  bool euNoDst = !strncmp(name, "Europe/Moscow", 13) || !strncmp(name, "Europe/Istanbul", 15) || !strncmp(name, "Europe/Minsk", 12);
  if (!euNoDst) {                     // table lives in flash: "prefix|rule" lines
    const char* p = TZ_TABLE;
    char line[64];
    while (pgm_read_byte(p)) {
      int k = 0; char c;
      while ((c = pgm_read_byte(p++)) && c != '\n') if (k < 63) line[k++] = c;
      line[k] = 0;
      char* bar = strchr(line, '|'); if (!bar) continue;
      *bar = 0;
      if (!strncmp(name, line, strlen(line))) { strlcpy(out, bar + 1, n); return; }
      if (!c) break;
    }
  }
  long m = offsetSec / 60, a = labs(m);         // POSIX sign is backwards (UTC+2 = "<+02>-2")
  if (a % 60) snprintf(out, n, "<%c%02ld%02ld>%c%ld:%02ld", m >= 0 ? '+' : '-', a / 60, a % 60, m >= 0 ? '-' : '+', a / 60, a % 60);
  else        snprintf(out, n, "<%c%02ld>%c%ld", m >= 0 ? '+' : '-', a / 60, m >= 0 ? '-' : '+', a / 60);
}

bool lookupTz(Cfg& c) {
  JsonDocument f, doc;
  f["timezone"] = true; f["utc_offset_seconds"] = true;
  char url[180];
  snprintf(url, sizeof(url), "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m&timezone=auto", c.lat, c.lon);
  if (!getJsonUrl(url, doc, f)) return false;
  strlcpy(c.tzName, doc["timezone"] | "UTC", sizeof(c.tzName));
  tzFromName(c.tzName, doc["utc_offset_seconds"] | 0L, c.tz, sizeof(c.tz));
  repf("Time zone: %s = %s", c.tzName, c.tz);
  return true;
}

bool joinFor(const char* ss, const char* pw, uint32_t ms) {
  WiFi.begin(ss, pw[0] ? pw : nullptr);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < ms) { delay(50); portalPump(); }
  return WiFi.status() == WL_CONNECTED;
}

// ---------------- the whole setup. Ends by restarting the board. ----------------
void runSetup() {
  rep("SETUP start");
  digitalWrite(TFT_LED, HIGH);
  draft = cfg;
  if (!cfg.ok) cfgDefaults(draft);
  sMsg = ""; sStage = SS_FORM;
  startPortal();
  drawSetupQR();
  int x, y;
  for (;;) {
    portalPump();
    bool tap = readTap(x, y);
    switch (sStage) {
      case SS_FORM:
        if (tap && cfg.ok && inBtn(B_CANCEL, x, y)) {
          setupMsg("Setup cancelled", "Back to the menu...");
          delay(1200); setupRestart(false);
        }
        break;

      case SS_CONNECT: {
        setupMsg("Joining Wi-Fi...", draft.ssid);
        if (!joinFor(draft.ssid, draft.pass, 20000)) {
          sMsg = String("Couldn't join \"") + draft.ssid + "\". Check the name and password (2.4 GHz only).";
          rep("SETUP: Wi-Fi join failed");
          setupMsg("Couldn't join that Wi-Fi", "Reload the setup page to see why.");
          delay(4000);
          WiFi.disconnect(false);
          sStage = SS_FORM; drawSetupQR();
          break;
        }
        setupMsg("Finding your town...", sTown.c_str());
        findTown(sTown);
        if (nPlaces == 0) {
          sMsg = "Couldn't find \"" + sTown + "\". Try the ZIP, or add the state (Springfield IL).";
          rep("SETUP: town not found");
          setupMsg("Town not found", "Reload the setup page to see why.");
          delay(4000);
          sStage = SS_FORM; drawSetupQR();
          break;
        }
        sStage = SS_CONFIRM;
        drawConfirm();
        break;
      }

      case SS_CONFIRM:
        if (!tap) break;
        if (inBtn(B_YES, x, y)) {
          const Place& p = places[pickIdx];
          strlcpy(draft.town, p.name, sizeof(draft.town));
          strlcpy(draft.state, p.state, sizeof(draft.state));
          strlcpy(draft.cc, p.cc, sizeof(draft.cc));
          draft.lat = p.lat; draft.lon = p.lon;
          setupMsg("Getting your time zone...", "");
          if (!lookupTz(draft) && !lookupTz(draft)) { strcpy(draft.tzName, "UTC"); strcpy(draft.tz, "UTC0"); }
          draft.ok = 1;
          cfg = draft;
          saveCfg();
          repf("SETUP saved: %s, %s (%s) %.4f %.4f", cfg.town, cfg.state, cfg.cc, cfg.lat, cfg.lon);
          setupMsg("SAVED!", "Starting the test...");
          delay(1500);
          stopPortal();
          setupRestart(true);
        } else if (inBtn(B_NEXT, x, y)) {
          if (nPlaces > 1) { pickIdx = (pickIdx + 1) % nPlaces; drawConfirm(); }
          else { sMsg = "Type the town again, or try the ZIP."; sStage = SS_FORM; drawSetupQR(); }
        } else if (inBtn(B_OVER, x, y)) {
          sMsg = ""; sStage = SS_FORM; drawSetupQR();
        }
        break;
    }
    delay(5);
  }
}

