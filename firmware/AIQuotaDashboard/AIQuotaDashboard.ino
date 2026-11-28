// AI Quota Dashboard - M5Stack PaperS3 (Phase 3: Wi-Fi / MQTT 実データ表示)
// 構成: Mac Collector -> MQTT (既存ブローカー, 認証あり) -> PaperS3 が購読して表示する。
// 認証情報は config.h に所有者が記述した平文をそのまま使う (所有者決定 2026-11-27: 暗号化は行わない)。
// 本体に Google / OpenAI の認証情報は一切持たない。
#include <M5Unified.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "quota_data.h"
#include "display.h"
#include "history.h"

// ---- 設定 (環境依存の値はすべて config.h に集約する。公開しても問題ないよう、本体に既定値を持たない) ----
#include "config.h"

static const char* TOPIC_AGY = "ai/quota/v1/agy";
static const char* TOPIC_CODEX = "ai/quota/v1/codex";
static const char* TOPIC_STATUS = "ai/quota/v1/collector/status";
static const char* TOPIC_MUSE = "ai/quota/v1/muse";
static const char* TOPIC_PRESENCE = PRESENCE_TOPIC;  // デスク在席 (ON/OFF)。実トピック名は config.h で指定
static const char* WEEKDAYS[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static QuotaData view = sampleData();
static bool haveRealData = false;
static time_t observedAgy = 0, observedCodex = 0;
static time_t lastLogAgy = 0, lastLogCodex = 0, lastLogClaude = 0;  // 履歴記録済みの observed_at (重複記録防止)
static int drawCount = 0;
static int curSlide = 0;                    // 0..3 (Phase 6 スライドショー)
static unsigned long lastAdvance = 0;       // 最後に自動遷移した時刻
static unsigned long holdUntil = 0;         // タッチ後の停止期限 (0 = 停止していない)
static unsigned long lastTapRelease = 0;    // 前回タップを離した時刻 (ダブルタップ判定用)
static bool deskPresent = true;             // デスク在席か (未受信時は在席扱いで通常動作)
static bool battAlert = false;              // 充電アラート中か (フッター左下の反転) (v13)
static int lastChargeState = 0;             // 直近の charge_state_t 数値 (電源ログ用) (v13)
static unsigned long lastPowerLog = 0;      // 最後に電源ログを書いた時刻 (v13)
static int prevChargeState = -1;            // 前回の charge_state_t 数値 (遷移検出用) (v14)
static bool alertBeeped = false;            // このアラート期間に要充電ビープを鳴らしたか (v14)
static bool fullLatched = false;            // 充電完了を検出したか (v14)
static bool fullBeeped = false;             // この完了期間に完了ビープを鳴らしたか (v14)
static int beepRemain = 0;                  // ビープ残り回数 (v14)
static unsigned long beepNextMs = 0;        // 次のビープ時刻 (v14)
static uint16_t beepFreq = 2000;            // ビープ周波数 (v14)
static unsigned long lastMinuteCheck = 0;
static unsigned long lastMqttRetry = 0;
static unsigned long pressStart = 0;
static int pressX = 0, pressY = 0;

static String cfgWifiSsid, cfgWifiPass, cfgMqttUser, cfgMqttPass;

// 曜日計算 (Sakamoto法, 0=日曜)
static int weekdayOf(int y, int m, int d) {
  static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// "2026-11-27T04:58:31+09:00" を epoch (JST固定オフセット) に変換する
static bool parseIso(const char* s, time_t& out) {
  if (!s) return false;
  int y, mo, d, h, mi, se;
  if (sscanf(s, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) < 6) return false;
  struct tm tmv = {};
  tmv.tm_year = y - 1900; tmv.tm_mon = mo - 1; tmv.tm_mday = d;
  tmv.tm_hour = h; tmv.tm_min = mi; tmv.tm_sec = se; tmv.tm_isdst = 0;
  out = mktime(&tmv);  // TZ は JST-9 に設定済み
  return out > 0;
}

static void formatWindow(WindowData& w, JsonObjectConst win, time_t now) {
  if (win.isNull() || win["remaining_percent"].isNull()) {
    w.percent = -1;
    return;
  }
  w.percent = win["remaining_percent"].as<int>();
  const char* reset = win["reset_at"] | "";
  time_t rt;
  if (parseIso(reset, rt)) {
    struct tm* lt = localtime(&rt);
    snprintf(w.reset_date, sizeof(w.reset_date), "%02d/%02d %s", lt->tm_mon + 1, lt->tm_mday,
             WEEKDAYS[weekdayOf(lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday)]);
    snprintf(w.reset_time, sizeof(w.reset_time), "%02d:%02d", lt->tm_hour, lt->tm_min);
    long diff = (long)(rt - now);
    if (diff < 0) diff = 0;  // 回復時刻を過ぎても新データが来るまで 100% には戻さない (仕様 §6)
    long days = diff / 86400, hours = (diff % 86400) / 3600, mins = (diff % 3600) / 60;
    if (days > 0) snprintf(w.eta, sizeof(w.eta), "%ldd %ldh", days, hours);
    else snprintf(w.eta, sizeof(w.eta), "%ldh %02ldm", hours, mins);
  }
}

static void refreshHeaderAndStale() {
  time_t now = time(nullptr);
  struct tm* lt = localtime(&now);
  snprintf(view.header_date, sizeof(view.header_date), "%02d-%02d %s",
           lt->tm_mon + 1, lt->tm_mday,
           WEEKDAYS[weekdayOf(lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday)]);
  snprintf(view.header_time, sizeof(view.header_time), "%02d:%02d", lt->tm_hour, lt->tm_min);
  if (haveRealData) {
    time_t oldest = observedAgy < observedCodex ? observedAgy : observedCodex;
    if (oldest > 0 && now - oldest > 15 * 60) {
      snprintf(view.mqtt_text, sizeof(view.mqtt_text), "STALE");
    } else if (mqtt.connected()) {
      snprintf(view.mqtt_text, sizeof(view.mqtt_text), "MQTT OK");
    }
  }
}

// 電源状態を取り込み、充電アラートの開始・終了を判定する (v13)。
// アラートは「充電していない状態で 3650mV 以下」で開始し、「充電開始または
// 3850mV 以上」で終了する。幅を持たせ、境目での反転のちらつきを防ぐ。
// 閾値は表示% 換算で約44% / 約69% にあたる (換算式: % = (mV-3300)/8)。
static void samplePower() {
  int mv = M5.Power.getBatteryVoltage();
  auto cs = M5.Power.getChargeState();
  lastChargeState = (int)cs;
  bool charging = (cs == m5::charge_state_t::charging) ||
                  (cs == m5::charge_state_t::full);
  if (!charging && mv > 0 && mv <= 3650) battAlert = true;
  else if (charging || mv >= 3850) battAlert = false;
  // 充電完了の検出 (v14): PaperS3 の充電状態は CHG_STAT ピン由来で「満充電」が
  // 返らないため、「充電中 → 非充電」への遷移が高電圧 (4100mV 以上) で起きたら
  // 充電器が満充電で停止したとみなす。充電再開か 4050mV 以下への低下で解除する。
  // 閾値は初期値で、電圧ログ検証 (12/3) の後に詰める。
  int csInt = (int)cs;
  if (prevChargeState == (int)m5::charge_state_t::charging &&
      csInt == (int)m5::charge_state_t::not_charging && mv >= 4100) {
    fullLatched = true;
    Serial.printf("[pwr] charge full detected (%dmV)\n", mv);
  }
  if (charging || (mv > 0 && mv <= 4050)) {
    fullLatched = false;
    fullBeeped = false;
  }
  if (!battAlert) alertBeeped = false;
  prevChargeState = csInt;
  view.battery = M5.Power.getBatteryLevel();
  view.batt_mv = mv;
  view.batt_alert = battAlert;
}

// ビープ開始 (v14)。実際の発音は loop() が非同期に処理する。
static void startBeeps(uint16_t freq, int count) {
  beepFreq = freq;
  beepRemain = count;
  beepNextMs = millis();
}

static void redraw(bool forceFull = false) {
  samplePower();
  refreshHeaderAndStale();
  drawCount++;
  bool full = forceFull || (drawCount % 10 == 0);  // 10回に1回は全画面リフレッシュ (ゴースト対策)
  M5.Display.setEpdMode(full ? epd_quality : epd_fast);
  disp::drawSlide(curSlide, view);
  M5.Display.display();
  M5.Display.waitDisplay();
}

static void applyPayload(const char* topic, JsonDocument& doc) {
  time_t now = time(nullptr);
  if (strcmp(topic, TOPIC_MUSE) == 0) {
    // Muse 利用状況 (Muse が Pi 経由で Publish する。Phase 6)
    view.claudeUsed = doc["used_percent"] | -1;
    const char* plan = doc["plan"] | "";
    if (plan[0]) snprintf(view.claudePlan, sizeof(view.claudePlan), "%s", plan);
    formatWindow(view.claudeWk, doc["limits"]["weekly"], now);
    time_t cObsT;
    if (parseIso(doc["observed_at"] | "", cObsT) && cObsT != lastLogClaude) {
      historyLog(cObsT, "Muse", -1, view.claudeWk.percent);
      lastLogClaude = cObsT;
    }
    redraw();
    return;
  }
  const char* obs = doc["observed_at"] | "";
  time_t obsT;
  bool hasObs = parseIso(obs, obsT);
  JsonObjectConst limits = doc["limits"];
  if (strcmp(topic, TOPIC_AGY) == 0) {
    formatWindow(view.agy5h, limits["5h"], now);
    formatWindow(view.agyWk, limits["weekly"], now);
    if (hasObs) {
      observedAgy = obsT;
      if (obsT != lastLogAgy) {
        historyLog(obsT, "agy", view.agy5h.percent, view.agyWk.percent);
        lastLogAgy = obsT;
      }
    }
  } else if (strcmp(topic, TOPIC_CODEX) == 0) {
    formatWindow(view.cx5h, limits["5h"], now);
    formatWindow(view.cxWk, limits["weekly"], now);
    if (hasObs) {
      observedCodex = obsT;
      if (obsT != lastLogCodex) {
        historyLog(obsT, "codex", view.cx5h.percent, view.cxWk.percent);
        lastLogCodex = obsT;
      }
    }
  } else {
    return;
  }
  if (hasObs) {
    struct tm* lt = localtime(&obsT);
    snprintf(view.updated, sizeof(view.updated), "%02d-%02d %02d:%02d",
             lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min);
  }
  haveRealData = true;
  snprintf(view.mqtt_text, sizeof(view.mqtt_text), "MQTT OK");
  redraw();
}

static void onMqttMessage(char* topic, byte* payload, unsigned int len) {
  if (strcmp(topic, TOPIC_PRESENCE) == 0) {
    // 在席連動: 不在の間はスライド回転と1分ごとの再描画を止め、電子ペーパーの描画回数を抑える
    bool present = (len == 2 && payload[0] == 'O' && payload[1] == 'N');
    if (present != deskPresent) {
      deskPresent = present;
      if (deskPresent) {
        lastAdvance = millis();
        redraw();  // 復帰時は即再描画して時計と残量を最新にする
      }
    }
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload, len) != DeserializationError::Ok) return;
  applyPayload(topic, doc);
}

static bool connectMqtt() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);
  mqtt.setBufferSize(2048);
  bool ok = mqtt.connect("papers3-ai-quota", cfgMqttUser.c_str(), cfgMqttPass.c_str());
  if (ok) {
    mqtt.subscribe(TOPIC_AGY, 1);
    mqtt.subscribe(TOPIC_CODEX, 1);
    mqtt.subscribe(TOPIC_STATUS, 1);
    mqtt.subscribe(TOPIC_MUSE, 1);
    mqtt.subscribe(TOPIC_PRESENCE, 1);
  }
  Serial.printf("[mqtt] connect %s (rc=%d)\n", ok ? "OK" : "FAILED", mqtt.state());
  return ok;
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(DISPLAY_ROTATION);
  Serial.begin(115200);
  delay(300);
  Serial.println("== AI Quota Dashboard v14 (battery alert + beeps + power logging) ==");
  historyBegin();
  lastAdvance = millis();

  setenv("TZ", "JST-9", 1);
  tzset();

  cfgWifiSsid = WIFI_SSID;
  cfgWifiPass = WIFI_PASSWORD;
  cfgMqttUser = MQTT_USER;
  cfgMqttPass = MQTT_PASSWORD;
  Serial.printf("[cfg] wifi_ssid %s / mqtt_user %s (値は表示しない)\n",
                cfgWifiSsid.isEmpty() ? "EMPTY" : "set", cfgMqttUser.isEmpty() ? "EMPTY" : "set");

  redraw();  // まずテストデータ (TEST DATA 表記) を表示する

  if (!cfgWifiSsid.isEmpty()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfgWifiSsid.c_str(), cfgWifiPass.c_str());
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
    Serial.printf("[wifi] %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "FAILED");
    if (WiFi.status() == WL_CONNECTED) {
      configTime(9 * 3600, 0, "ntp.nict.jp", "pool.ntp.org");
      // 時刻同期を最大10秒待つ (ヘッダー時計と STALE 判定のため)
      t0 = millis();
      while (time(nullptr) < 1700000000 && millis() - t0 < 10000) delay(250);
      connectMqtt();
      redraw();
    } else {
      snprintf(view.mqtt_text, sizeof(view.mqtt_text), "WiFi NG");
      redraw();
    }
  }
}

void loop() {
  M5.update();
  if (WiFi.status() == WL_CONNECTED) {
    if (!mqtt.connected() && millis() - lastMqttRetry > 10000) {
      lastMqttRetry = millis();
      if (!connectMqtt() && haveRealData) {
        snprintf(view.mqtt_text, sizeof(view.mqtt_text), "MQTT NG");
        redraw();
      }
    }
    mqtt.loop();
  }
  // スライドショー: 8秒ごとに自動遷移する。タッチ停止中は遷移しない。
  if (holdUntil > 0 && millis() >= holdUntil) {
    holdUntil = 0;
    lastAdvance = millis();  // 復帰直後に即遷移しないよう基点をリセットする
  }
  if (holdUntil == 0 && deskPresent && millis() - lastAdvance > 8000) {
    lastAdvance = millis();
    curSlide = (curSlide + 1) % 4;
    redraw();
  }
  // タッチ: 触れたらそのスライドに最大15分とどまる。スワイプは 左=次 / 右=前。
  // 固定中にダブルタップ (400ms 以内の2回タップ) すると固定を解除し、自動遷移へ復帰する。
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    pressStart = millis();
    pressX = t.x;
    pressY = t.y;
  }
  if (t.wasReleased() && pressStart > 0) {
    pressStart = 0;
    int dx = t.x - pressX;
    int dy = t.y - pressY;
    bool swipeL = (dx <= -60 && abs(dx) > abs(dy));
    bool swipeR = (dx >= 60 && abs(dx) > abs(dy));
    if (swipeL || swipeR) {
      curSlide = swipeL ? (curSlide + 1) % 4 : (curSlide + 3) % 4;
      holdUntil = millis() + 15UL * 60UL * 1000UL;
      lastTapRelease = 0;
    } else if (lastTapRelease > 0 && millis() - lastTapRelease <= 400) {
      holdUntil = 0;  // ダブルタップ: 固定解除
      lastTapRelease = 0;
    } else {
      lastTapRelease = millis();
      holdUntil = millis() + 15UL * 60UL * 1000UL;
    }
    lastAdvance = millis();
    redraw();
  }
  // 1分ごとに時計・あと・STALE を更新する (スライド停止中も表示は最新に保つ)
  if (millis() - lastMinuteCheck > 60000) {
    lastMinuteCheck = millis();
    if (deskPresent && time(nullptr) > 1700000000) redraw();
  }
  // 電源ログを1分ごとに SD へ記録する (v13)。不在時も記録は続ける
  // (電圧推移の検証が目的なので、描画しない間もサンプルを欠かさない)。
  if (millis() - lastPowerLog > 60000) {
    lastPowerLog = millis();
    time_t now = time(nullptr);
    if (now > 1700000000) {
      samplePower();
      powerLog(now, view.batt_mv, view.battery, lastChargeState);
    }
  }
  // ビープ (v14): 在席中だけ鳴らす。各事象につき1回だけ (期間フラグで管理)。
  // 不在の間に事象が起きていた場合は、復帰した時点で鳴らす。
  if (deskPresent && battAlert && !alertBeeped) {
    alertBeeped = true;
    startBeeps(1760, 2);  // 要充電: やや低めを2回
    Serial.println("[beep] need charge");
  }
  if (deskPresent && fullLatched && !fullBeeped) {
    fullBeeped = true;
    startBeeps(2637, 3);  // 充電完了: 高めを3回
    Serial.println("[beep] charge full");
  }
  if (beepRemain > 0 && (long)(millis() - beepNextMs) >= 0) {
    M5.Speaker.tone(beepFreq, 120);
    beepRemain--;
    beepNextMs = millis() + 220;
  }
  delay(20);
}
