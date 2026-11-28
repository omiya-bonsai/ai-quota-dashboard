#!/usr/bin/env python3
"""540x960 プレビューPNG生成 v2 (所有者モック準拠レイアウト)。
フォントは UDEV Gothic (JetBrains Mono + BIZ UDゴシック合成, OFL-1.1) を全テキストに使用。
実機も英数字=JetBrains Mono / 日本語=UDEVサブセットで同フォント系のため、v1より字形が近い。
座標は firmware の display.h と同一設計。"""
import os
from PIL import Image, ImageDraw, ImageFont

FONT_DIR = os.environ.get("UDEV_FONT_DIR", "/tmp/fonts/UDEVGothic_v2.2.0")
B = os.path.join(FONT_DIR, "UDEVGothic-Bold.ttf")
R = os.path.join(FONT_DIR, "UDEVGothic-Regular.ttf")
W, H, M, DIV, RX = 540, 960, 24, 340, 356

def f(bold, size): return ImageFont.truetype(B if bold else R, size)

img = Image.new("L", (W, H), 255)
d = ImageDraw.Draw(img)
K = 0

def txt(x, y, s, size, bold=True, anchor="la", fill=K):
    d.text((x, y), s, font=f(bold, size), anchor=anchor, fill=fill)

def chip(x, y, s):
    d.rounded_rectangle([x, y, x + 68, y + 40], 9, fill=K)
    txt(x + 34, y + 7, s, 24, anchor="ma", fill=255)

def refresh_icon(cx, cy):
    d.arc([cx - 11, cy - 11, cx + 11, cy + 11], 300, 200, fill=K, width=3)
    d.polygon([(cx + 9, cy - 14), (cx + 16, cy - 3), (cx + 3, cy - 4)], fill=K)

def window(top, chip_label, pct, rdate, rtime, eta, warn=None):
    chip(M, top + 4, chip_label)
    txt(108, top, "残使用量", 27)
    if pct == 0:
        txt(108, top + 34, "LIMIT", 52)
        txt(108, top + 88, "REACHED", 24)
    elif 1 <= pct < 10:
        s = f"{pct}%"
        tw = d.textlength(s, font=f(True, 56))
        d.rectangle([104, top + 30, 112 + tw, top + 94], fill=K)
        txt(108, top + 34, s, 56, fill=255)
    else:
        txt(108, top + 32, f"{pct}%", 58)
        if warn: txt(108 + 178, top + 50, warn, 27)
    # バー (角丸・残りは白)
    by = top + 106
    d.rounded_rectangle([108, by, 108 + 216, by + 20], 9, outline=K, width=2)
    fw = int(212 * pct / 100)
    if fw > 6: d.rounded_rectangle([110, by + 2, 110 + fw, by + 18], 7, fill=K)
    # 回復欄
    d.line([DIV, top + 2, DIV, top + 130], fill=K, width=1)
    refresh_icon(RX + 10, top + 12)
    txt(RX + 28, top, "回復日時", 27)
    txt(RX, top + 38, rdate, 21)
    txt(RX, top + 62, rtime, 40)
    txt(RX, top + 106, f"（あと {eta}）", 20, bold=False)

def provider(top, name, sub, icon, w5, wk):
    _ic = "icon_google.png" if icon == "G" else "icon_openai.png"
    img.paste(_Im.open(os.path.join(os.path.dirname(__file__), "..", "assets", "icons", _ic)).convert("L"), (M + 2, top + 8))
    d.line([88, top + 12, 88, top + 74], fill=K, width=1)
    txt(104, top + 14, name, 27)
    txt(104, top + 52, sub, 21, bold=False)
    window(top + 92, "5h", *w5)
    window(top + 92 + 142, "week", *wk)

# ヘッダー (アイコンはPNGを貼る)
from PIL import Image as _Im
img.paste(_Im.open(os.path.join(os.path.dirname(__file__), "..", "assets", "icons", "icon_terminal.png")).convert("L"), (M, 17))
txt(98, 26, "AI CLI Quota Monitor", 21)
txt(98, 60, "agy-cli / codex-cli", 21, bold=False)
txt(W - M, 24, "2026-11/27 Fri", 16, anchor="ra")
txt(W - M, 44, "01:42", 44, anchor="ra")
d.line([0, 108, W, 108], fill=K, width=2)
provider(108, "Google Antigravity CLI", "(agy-cli) — Gemini", "G",
         (72, "11/27 Fri", "05:30", "3h 48m", None),
         (64, "11/30 Mon", "09:15", "3d 7h", None))
d.line([0, 494, W, 494], fill=K, width=2)
provider(494, "OpenAI Codex CLI", "(codex-cli)", "O",
         (48, "11/27 Fri", "03:20", "1h 38m", "注意"),
         (82, "12/01 Tue", "11:40", "4d 9h", None))
d.line([0, 868, W, 868], fill=K, width=2)
# フッター
d.arc([M, 884, M + 28, 912], 180, 270, fill=K, width=3)
d.arc([M + 5, 889, M + 23, 907], 180, 270, fill=K, width=3)
d.ellipse([M + 11, 902, M + 17, 908], fill=K)
txt(M + 36, 896, "MQTT OK", 22)
d.line([196, 884, 196, 944], fill=K, width=1)
txt(212, 898, "更新: 11-27 01:42", 21, bold=False)
d.line([404, 884, 404, 944], fill=K, width=1)
d.rectangle([410, 896, 462, 922], outline=K, width=2)
d.rectangle([463, 903, 468, 915], fill=K)
for i in range(4):
    d.rectangle([415 + i * 11, 901, 423 + i * 11, 917], fill=K)
txt(474, 898, "86%", 22)

out = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "assets", "preview-540x960.png"))
img.save(out)
print("saved", out, img.size)
