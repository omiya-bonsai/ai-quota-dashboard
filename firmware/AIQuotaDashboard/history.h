// history.h - 利用履歴を microSD へ CSV 追記する (将来のリコメンド機能の材料)
// 画面表示には影響しない。SD が無い・書けない場合も、本体の動作は止めない。
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

// PaperS3 microSD ピン (公式 PinMap): CS=47, SCK=39, MOSI=38, MISO=40
static bool histSdReady = false;

static bool historyBegin() {
  SPI.begin(39, 40, 38, 47);
  histSdReady = SD.begin(47, SPI, 16000000);
  Serial.printf("[hist] SD %s\n", histSdReady ? "ready" : "not available");
  return histSdReady;
}

// 1サンプルを月別 CSV (/quota-YYYY-MM.csv) へ追記する。
// pct は残量% (0..100)。提供されない窓は -1 のまま記録する (推測で補完しない)。
static void historyLog(time_t epoch, const char* provider, int pct5h, int pctWeek) {
  if (epoch <= 0) return;
  if (!histSdReady && !historyBegin()) return;
  struct tm* lt = localtime(&epoch);
  char path[24];
  snprintf(path, sizeof(path), "/quota-%04d-%02d.csv", lt->tm_year + 1900, lt->tm_mon + 1);
  bool isNew = !SD.exists(path);
  File f = SD.open(path, FILE_APPEND);
  if (!f) {
    histSdReady = false;  // 次回に再マウントを試す
    return;
  }
  if (isNew) f.println("observed_epoch,provider,pct_5h,pct_week");
  size_t written = f.printf("%lld,%s,%d,%d\n", (long long)epoch, provider, pct5h, pctWeek);
  f.close();
  if (written > 0) {
    Serial.printf("[hist] logged %s -> %s\n", provider, path);
  } else {
    histSdReady = false;
    Serial.printf("[hist] write FAILED %s\n", provider);
  }
}
