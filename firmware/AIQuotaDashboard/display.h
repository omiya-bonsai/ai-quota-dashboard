// display.h - PaperS3 描画 (540x960 縦型, v10: スライドショー対応)
// 方針 (所有者指示): 文字・数字・記号はフォント、イラスト・図は PNG 画像を使う。
// フォント: JetBrains Mono Bold 12/14/16/20pt (実測 advance JB12=14, JB14=16, JB16=19, JB20=23)
// 日本語: UDEV Gothic Bold サブセット (udev_subset.h)、無い字は M5GFX 内蔵ゴシックへフォールバック。
// スライド: [0] 総合 / [1] agy 詳細 / [2] Codex 詳細 / [3] Muse 利用状況 (Phase 6 仕様)
#pragma once
#include <M5Unified.h>
#include <string.h>
#include "quota_data.h"
#include "JetBrainsMonoBold12.h"
#include "JetBrainsMonoBold14.h"
#include "JetBrainsMonoBold16.h"
#include "JetBrainsMonoBold20.h"
#include "udev_subset.h"
#include "icons.h"

namespace disp {

constexpr int W = 540;
constexpr int MARGIN = 24;
constexpr int DIV_X = 340;    // 縦区切り線 (slide[0])
constexpr int RIGHT_X = 356;  // 回復欄の左端 (slide[0])

inline void setJB(const GFXfont* f, float scale) {
  M5.Display.setFont(f);
  M5.Display.setTextSize(scale);
}
inline void textJB(int x, int y, uint8_t datum, const char* s, const GFXfont* f, float scale = 1.0f) {
  auto& d = M5.Display;
  setJB(f, scale);
  d.setTextDatum(datum);
  d.drawString(s, x, y);
  d.setTextSize(1.0f);
}
inline int jbWidth(const char* s, const GFXfont* f, float scale) {
  auto& d = M5.Display;
  setJB(f, scale);
  int w = d.textWidth(s);
  d.setTextSize(1.0f);
  return w;
}

// UDEVサブセットで日本語文字列を描く (全角のみ, advance=size px)。描画した幅を返す。
inline int drawJA(int x, int y, const char* s, int size) {
  auto& d = M5.Display;
  const uint8_t* bmp = (size >= 26) ? UDEV_BMP_26 : UDEV_BMP_20;
  const SubsetGlyph* tbl = (size >= 26) ? UDEV_GLYPHS_26 : UDEV_GLYPHS_20;
  int n = (size >= 26) ? UDEV_N_26 : UDEV_N_20;
  int bpg = (size >= 26) ? UDEV_BYTES_PER_GLYPH_26 : UDEV_BYTES_PER_GLYPH_20;
  uint8_t buf[104];
  int cx = x;
  while (*s) {
    uint32_t cp; int len;
    uint8_t c = (uint8_t)*s;
    if (c < 0x80) { cp = c; len = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
    else { cp = c & 0x07; len = 4; }
    for (int i = 1; i < len; i++) cp = (cp << 6) | (s[i] & 0x3F);
    bool found = false;
    for (int i = 0; i < n; i++) {
      if (tbl[i].codepoint == cp) {
        memcpy_P(buf, bmp + tbl[i].offset, bpg);
        d.drawBitmap(cx, y, buf, size, size, TFT_BLACK, TFT_WHITE);
        found = true; break;
      }
    }
    if (!found) {
      char one[5] = {0}; memcpy(one, s, len);
      d.setFont(size >= 26 ? &lgfx::fonts::lgfxJapanGothic_24 : &lgfx::fonts::lgfxJapanGothic_20);
      d.setTextDatum(TL_DATUM); d.drawString(one, cx, y);
    }
    cx += size; s += len;
  }
  return cx - x;
}

// ---- 共通ヘッダー / フッター ----
inline void drawHeader(const QuotaData& q, int slideIdx) {
  auto& d = M5.Display;
  d.drawPng(ICON_TERMINAL, ICON_TERMINAL_LEN, MARGIN, 12);
  textJB(88, 18, TL_DATUM, "AI CLI Quota Monitor", &JetBrainsMonoNLNerdFontMono_Bold14pt7b, 1.0f);
  const char* sub = slideIdx == 1   ? "Google Antigravity CLI"
                    : slideIdx == 2 ? "OpenAI Codex CLI"
                    : slideIdx == 3 ? "Muse"
                                    : "agy-cli / codex-cli";
  textJB(88, 54, TL_DATUM, sub, &JBM_Bold12pt7b, 1.0f);
  d.drawFastHLine(0, 96, W, TFT_BLACK);
}

// フッター中央は2行: 1行目は現在日付 (ラベルなし。2行目の「更新」と行が分かれており、
// 時刻を含まないため更新タイミングとは誤解されない)、2行目は slide[0] が更新時刻、
// それ以外はスライド番号 "n / 4"。
inline void drawFooter(const QuotaData& q, int slideIdx) {
  auto& d = M5.Display;
  const int D1 = 184, D2 = 354;  // 中央を狭め (222->170)、右を広げた (134->186)
  d.drawFastHLine(0, 856, W, TFT_BLACK);
  d.drawFastVLine(D1, 870, 76, TFT_BLACK);
  d.drawFastVLine(D2, 870, 76, TFT_BLACK);
  // 左端 (0..D1): 上 = WiFi + MQTT、下 = バッテリー + %。いずれもセグメント中央揃え
  // 充電アラート中 (v13) は左セグメント全体を黒地に反転し、白文字と反転アイコンで描く
  if (q.batt_alert) {
    d.fillRect(0, 857, D1, 103, TFT_BLACK);
    d.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  int tw1 = (int)(strlen(q.mqtt_text) * 14 * 0.9f + 0.5f);
  int x1 = (D1 - (26 + 6 + tw1)) / 2;
  if (q.batt_alert) d.drawPng(ICON_WIFI_INV, ICON_WIFI_INV_LEN, x1, 874);
  else d.drawPng(ICON_WIFI, ICON_WIFI_LEN, x1, 874);
  textJB(x1 + 32, 872, TL_DATUM, q.mqtt_text, &JBM_Bold12pt7b, 0.9f);
  int cells = (q.battery * 4 + 50) / 100;
  if (cells < 0) cells = 0;
  if (cells > 4) cells = 4;
  char bp[8];
  snprintf(bp, sizeof(bp), "%d%%", q.battery);
  int tw2 = (int)(strlen(bp) * 14 * 0.9f + 0.5f);
  int x2 = (D1 - (46 + 8 + tw2)) / 2;  // バッテリーアイコン実寸は 46x24
  if (q.batt_alert) d.drawPng(ICON_BATTERY_INV[cells], ICON_BATTERY_INV_LEN[cells], x2, 912);
  else d.drawPng(ICON_BATTERY[cells], ICON_BATTERY_LEN[cells], x2, 912);
  textJB(x2 + 54, 906, TL_DATUM, bp, &JBM_Bold12pt7b, 0.9f);
  if (q.batt_alert) d.setTextColor(TFT_BLACK, TFT_WHITE);
  // 中央 (D1..D2): 上 = 日付 (西暦なし)、下 = 更新 or スライド番号。中央揃え
  int dw = (int)(strlen(q.header_date) * 14 * 0.85f + 0.5f);
  textJB(D1 + (D2 - D1 - dw) / 2, 872, TL_DATUM, q.header_date, &JBM_Bold12pt7b, 0.85f);
  if (slideIdx == 0) {
    int uw = (int)(strlen(q.updated) * 14 * 0.75f + 0.5f);
    int xs = D1 + (D2 - D1 - (40 + 6 + uw)) / 2;
    drawJA(xs, 906, "更新", 20);
    textJB(xs + 46, 908, TL_DATUM, q.updated, &JBM_Bold12pt7b, 0.75f);
  } else {
    char ind[8];
    snprintf(ind, sizeof(ind), "%d / 4", slideIdx + 1);
    int iw = (int)(strlen(ind) * 14 + 0.5f);
    textJB(D1 + (D2 - D1 - iw) / 2, 908, TL_DATUM, ind, &JBM_Bold12pt7b, 1.0f);
  }
  // 右端 (D2..W): 現在時刻を大きく (20pt) 中央揃えで目立たせる
  int hw = (int)(strlen(q.header_time) * 23 + 0.5f);
  textJB(D2 + (W - D2 - hw) / 2, 882, TL_DATUM, q.header_time,
         &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.0f);
}

// ---- slide[0] 用の窓 ----
inline void drawWindow(int winY, bool isWeek, const WindowData& w) {
  auto& d = M5.Display;
  d.fillRoundRect(MARGIN, winY + 4, 68, 36, 8, TFT_BLACK);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  textJB(MARGIN + 34, winY + 9, top_center, isWeek ? "week" : "5h", &JBM_Bold12pt7b, 1.0f);
  d.setTextColor(TFT_BLACK, TFT_WHITE);
  const int midX = 104;
  drawJA(midX, winY + 2, "残使用量", 26);
  if (w.percent < 0) {
    textJB(midX, winY + 36, TL_DATUM, "--%", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.5f);
  } else if (w.percent == 0) {
    textJB(midX, winY + 44, TL_DATUM, "LIMIT", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.2f);
  } else {
    char pct[8];
    snprintf(pct, sizeof(pct), "%d%%", w.percent);
    int pw = jbWidth(pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.5f);
    if (w.percent <= 9) {
      d.fillRect(midX - 4, winY + 38, pw + 10, 58, TFT_BLACK);
      d.setTextColor(TFT_WHITE, TFT_BLACK);
      textJB(midX + 1, winY + 42, TL_DATUM, pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.5f);
      d.setTextColor(TFT_BLACK, TFT_WHITE);
    } else {
      textJB(midX, winY + 36, TL_DATUM, pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.5f);
    }
    if (w.percent < 20) drawJA(midX + pw + 18, winY + 52, "警告", 20);
    else if (w.percent < 50) drawJA(midX + pw + 18, winY + 52, "注意", 20);
  }
  const int barW = 220, barY = winY + 108, barH = 16;
  d.drawRoundRect(midX, barY, barW, barH, 7, TFT_BLACK);
  if (w.percent > 0) {
    int fw = (barW - 4) * w.percent / 100;
    if (fw > 0) d.fillRoundRect(midX + 2, barY + 2, fw, barH - 4, 5, TFT_BLACK);
  }
  d.drawFastVLine(DIV_X, winY + 4, 128, TFT_BLACK);
  d.drawPng(ICON_REFRESH, ICON_REFRESH_LEN, RIGHT_X, winY + 2);
  drawJA(RIGHT_X + 34, winY + 4, "回復日時", 20);
  if (w.percent >= 0) {
    textJB(RIGHT_X, winY + 38, TL_DATUM, w.reset_date, &JBM_Bold12pt7b, 1.0f);
    textJB(RIGHT_X, winY + 64, TL_DATUM, w.reset_time, &JBM_Bold16pt7b, 1.15f);
    int adv = drawJA(RIGHT_X, winY + 106, "あと", 20);
    char eta[16];
    snprintf(eta, sizeof(eta), " %s", w.eta);
    textJB(RIGHT_X + adv, winY + 108, TL_DATUM, eta, &JBM_Bold12pt7b, 0.95f);
  } else {
    textJB(RIGHT_X, winY + 44, TL_DATUM, "--/-- ---", &JBM_Bold12pt7b, 1.0f);
    drawJA(RIGHT_X, winY + 78, "未提供", 20);
  }
}

inline void drawProvider(int topY, bool isGoogle, const char* name, const char* sub,
                         const WindowData& five, const WindowData& week) {
  auto& d = M5.Display;
  if (isGoogle) d.drawPng(ICON_GOOGLE, ICON_GOOGLE_LEN, MARGIN + 2, topY + 8);
  else d.drawPng(ICON_OPENAI, ICON_OPENAI_LEN, MARGIN + 2, topY + 8);
  d.drawFastVLine(92, topY + 10, 56, TFT_BLACK);
  textJB(104, topY + 10, TL_DATUM, name, &JetBrainsMonoNLNerdFontMono_Bold14pt7b, 1.05f);
  textJB(104, topY + 40, TL_DATUM, sub, &JBM_Bold12pt7b, 1.0f);
  drawWindow(topY + 76, false, five);
  drawWindow(topY + 228, true, week);
}

// ---- 詳細スライド用の大きな窓 ----
inline void drawWindowBig(int winY, bool isWeek, const WindowData& w) {
  auto& d = M5.Display;
  d.fillRoundRect(MARGIN, winY, 84, 44, 8, TFT_BLACK);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  textJB(MARGIN + 42, winY + 11, top_center, isWeek ? "week" : "5h", &JetBrainsMonoNLNerdFontMono_Bold14pt7b, 1.0f);
  d.setTextColor(TFT_BLACK, TFT_WHITE);
  drawJA(124, winY + 7, "残使用量", 26);
  if (w.percent < 0) {
    textJB(MARGIN, winY + 56, TL_DATUM, "--%", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
  } else if (w.percent == 0) {
    textJB(MARGIN, winY + 64, TL_DATUM, "LIMIT", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.5f);
  } else {
    char pct[8];
    snprintf(pct, sizeof(pct), "%d%%", w.percent);
    int pw = jbWidth(pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
    if (w.percent <= 9) {
      d.fillRect(MARGIN - 4, winY + 58, pw + 10, 88, TFT_BLACK);
      d.setTextColor(TFT_WHITE, TFT_BLACK);
      textJB(MARGIN + 1, winY + 62, TL_DATUM, pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
      d.setTextColor(TFT_BLACK, TFT_WHITE);
    } else {
      textJB(MARGIN, winY + 56, TL_DATUM, pct, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
    }
    if (w.percent < 20) drawJA(MARGIN + pw + 18, winY + 86, "警告", 20);
    else if (w.percent < 50) drawJA(MARGIN + pw + 18, winY + 86, "注意", 20);
  }
  const int barY = winY + 158;
  d.drawRoundRect(MARGIN, barY, 492, 20, 9, TFT_BLACK);
  if (w.percent > 0) {
    int fw = 488 * w.percent / 100;
    if (fw > 0) d.fillRoundRect(MARGIN + 2, barY + 2, fw, 16, 7, TFT_BLACK);
  }
  d.drawPng(ICON_REFRESH, ICON_REFRESH_LEN, MARGIN, winY + 192);
  drawJA(58, winY + 194, "回復日時", 20);
  if (w.percent >= 0) {
    textJB(150, winY + 196, TL_DATUM, w.reset_date, &JBM_Bold12pt7b, 1.0f);
    textJB(288, winY + 190, TL_DATUM, w.reset_time, &JBM_Bold16pt7b, 1.15f);
    textJB(516, winY + 196, TR_DATUM, w.eta, &JBM_Bold12pt7b, 1.0f);
  } else {
    drawJA(150, winY + 194, "未提供", 20);
  }
}

inline void drawDetailSlide(const QuotaData& q, bool isGoogle) {
  auto& d = M5.Display;
  if (isGoogle) d.drawPng(ICON_GOOGLE_BIG, ICON_GOOGLE_BIG_LEN, MARGIN, 112);
  else d.drawPng(ICON_OPENAI_BIG, ICON_OPENAI_BIG_LEN, MARGIN, 112);
  textJB(MARGIN, 212, TL_DATUM, isGoogle ? "Google Antigravity CLI" : "OpenAI Codex CLI",
         &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 0.95f);
  textJB(MARGIN, 264, TL_DATUM, isGoogle ? "(agy-cli) - Gemini" : "(codex-cli)", &JBM_Bold12pt7b, 1.1f);
  drawWindowBig(316, false, isGoogle ? q.agy5h : q.cx5h);
  drawWindowBig(586, true, isGoogle ? q.agyWk : q.cxWk);
}

// ---- slide[3] Muse 利用状況 (使用済み% と 残量% を併記するプロトタイプ) ----
inline void drawGaugeBlock(int y, const char* label, int pct) {
  auto& d = M5.Display;
  drawJA(MARGIN, y, label, 26);
  if (pct < 0) {
    textJB(MARGIN, y + 42, TL_DATUM, "--%", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
  } else {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", pct);
    textJB(MARGIN, y + 42, TL_DATUM, buf, &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.8f);
  }
  d.drawRoundRect(MARGIN, y + 146, 492, 20, 9, TFT_BLACK);
  if (pct > 0) {
    int fw = 488 * pct / 100;
    if (fw > 0) d.fillRoundRect(MARGIN + 2, y + 148, fw, 16, 7, TFT_BLACK);
  }
}

inline void drawClaudeSlide(const QuotaData& q) {
  auto& d = M5.Display;
  textJB(MARGIN, 114, TL_DATUM, "Muse", &JetBrainsMonoNLNerdFontMono_Bold20pt7b, 1.1f);
  drawJA(196, 112, "利用状況", 26);
  int adv = drawJA(MARGIN, 164, "パワープラン", 20);
  if (q.claudePlan[0]) {
    char pl[24];
    snprintf(pl, sizeof(pl), " (%s)", q.claudePlan);
    textJB(MARGIN + adv, 166, TL_DATUM, pl, &JBM_Bold12pt7b, 1.0f);
  }
  drawGaugeBlock(232, "使用済み", q.claudeUsed);
  drawGaugeBlock(462, "残量", q.claudeWk.percent);
  // 回復 (週間リセット)
  d.drawPng(ICON_REFRESH, ICON_REFRESH_LEN, MARGIN, 662);
  drawJA(58, 664, "回復日時", 20);
  if (q.claudeWk.percent >= 0) {
    textJB(150, 666, TL_DATUM, q.claudeWk.reset_date, &JBM_Bold12pt7b, 1.0f);
    textJB(288, 660, TL_DATUM, q.claudeWk.reset_time, &JBM_Bold16pt7b, 1.15f);
    textJB(516, 666, TR_DATUM, q.claudeWk.eta, &JBM_Bold12pt7b, 1.0f);
  } else {
    drawJA(150, 664, "未提供", 20);
  }
  // 残りトークン (Muse 側の取得手段では正確な残量が得られないため未提供)
  drawJA(MARGIN, 728, "残りトークン", 20);
  drawJA(170, 728, "未提供", 20);
  textJB(MARGIN, 784, TL_DATUM, "via Muse / Pi relay (prototype)", &JBM_Bold12pt7b, 0.9f);
}

inline void drawSlide(int idx, const QuotaData& q) {
  auto& d = M5.Display;
  d.fillScreen(TFT_WHITE);
  d.setTextColor(TFT_BLACK, TFT_WHITE);
  drawHeader(q, idx);
  if (idx == 0) {
    drawProvider(96, true, "Google Antigravity CLI", "(agy-cli) - Gemini", q.agy5h, q.agyWk);
    d.drawFastHLine(0, 476, W, TFT_BLACK);
    drawProvider(476, false, "OpenAI Codex CLI", "(codex-cli)", q.cx5h, q.cxWk);
  } else if (idx == 1) {
    drawDetailSlide(q, true);
  } else if (idx == 2) {
    drawDetailSlide(q, false);
  } else {
    drawClaudeSlide(q);
  }
  drawFooter(q, idx);
}

// 後方互換 (slide[0])
inline void drawDashboard(const QuotaData& q) { drawSlide(0, q); }

}  // namespace disp
