// quota_data.h - 表示用データ構造 (Phase 3: 実データ対応)
// percent が -1 の窓は「未提供」として --% 表示にする。CLI が提供しない値は推測で補完しない。
#pragma once
#include <Arduino.h>

struct WindowData {
  int percent;            // 残量% (0..100)。-1 は未提供
  char reset_date[12];    // "11/27 Fri"
  char reset_time[6];     // "05:30"
  char eta[12];           // "3h 48m" / "3d 7h"
};

struct QuotaData {
  WindowData agy5h, agyWk, cx5h, cxWk;
  WindowData claudeWk;    // Muse 週間窓 (percent は残量%)
  int claudeUsed;         // Muse 使用済み% (slide[3] 併記用)。-1 は未取得
  char claudePlan[16];    // "Power" など
  char header_date[24];   // "11-27 Fri"
  char header_time[6];    // "01:42"
  char mqtt_text[12];     // "MQTT OK" / "TEST DATA" / "STALE" / "WiFi NG" / "MQTT NG"
  char updated[22];       // "11-27 01:42"
  int battery;            // %
  int batt_mv;            // バッテリー電圧 (mV)。-1 は未取得 (v13)
  bool batt_alert;        // 充電アラート中か (フッター左下を反転表示する) (v13)
};

// Phase 1 のテストデータ (モック準拠の架空値)。実データ到着までの仮表示にのみ使う。
inline QuotaData sampleData() {
  QuotaData d;
  d.agy5h = {72, "11/27 Fri", "05:30", "3h 48m"};
  d.agyWk = {64, "11/30 Mon", "09:15", "3d 7h"};
  d.cx5h  = {48, "11/27 Fri", "03:20", "1h 38m"};
  d.cxWk  = {82, "12/01 Tue", "11:40", "4d 9h"};
  d.claudeWk = {64, "11/27 Fri", "05:01", "1h 07m"};
  d.claudeUsed = 36;
  snprintf(d.claudePlan, sizeof(d.claudePlan), "Power");
  snprintf(d.header_date, sizeof(d.header_date), "11-27 Fri");
  snprintf(d.header_time, sizeof(d.header_time), "01:42");
  snprintf(d.mqtt_text, sizeof(d.mqtt_text), "TEST DATA");
  snprintf(d.updated, sizeof(d.updated), "11-27 01:42");
  d.battery = 86;
  d.batt_mv = 3980;
  d.batt_alert = false;
  return d;
}
