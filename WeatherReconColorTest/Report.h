#pragma once
// =====================================================================
//  Report.h  -  everything the test does also goes to the USB port
//  (Serial Monitor, 115200 baud, on the Squix board's COM port)
//  for bug reports.  Every line starts with [SQX]
//  Weather Recon Color Board Test v1.0  -  by Squirrel Hunter XP
// =====================================================================

void rep(const char* s) {
  Serial.print("[SQX] ");
  Serial.print(millis() / 1000);
  Serial.print("s  ");
  Serial.println(s);
}

void repf(const char* fmt, ...) {
  char buf[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  rep(buf);
}

void reportBoard() {
  rep("==================================================");
  repf("%s v%s  -  by Squirrel Hunter XP", TEST_NAME, TEST_VERSION);
  repf("Chip ID      : %06X", ESP.getChipId());
  repf("CPU          : %u MHz", ESP.getCpuFreqMHz());
  repf("Flash (real) : %u KB  (D1 mini Pro = 16384 KB, D1 mini = 4096 KB)",
       ESP.getFlashChipRealSize() / 1024);
  repf("Free RAM     : %u bytes", ESP.getFreeHeap());
  repf("Core         : %s", ESP.getCoreVersion().c_str());
  repf("Reset reason : %s", ESP.getResetReason().c_str());
  rep("==================================================");
}
