#!/usr/bin/env python3
"""v9 レイアウトのプレビュー (実機ファームの座標・実測advanceに合わせた近似描画)"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
JB = "/tmp/JetBrainsMono-Bold.ttf"
UDEV = "/tmp/fonts/UDEVGothic_v2.2.0/UDEVGothic-Bold.ttf"
ICONS = os.path.join(ROOT, "assets", "icons")
W, H = 540, 960
img = Image.new("L", (W, H), 255)
d = ImageDraw.Draw(img)

def jb(x, y, s, adv, anchor="la"):
    px = max(8, round(adv / 0.6))
    d.text((x, y), s, font=ImageFont.truetype(JB, px), fill=0, anchor=anchor)

def ja(x, y, s, size):
    d.text((x, y), s, font=ImageFont.truetype(UDEV, size), fill=0, anchor="la")

def paste(name, x, y):
    ic = Image.open(os.path.join(ICONS, name))
    img.paste(ic, (x, y), ic if ic.mode == "RGBA" else None)

def window(winY, chip, pct, warn, date, time_, eta):
    d.rounded_rectangle([24, winY+4, 92, winY+40], radius=8, fill=0)
    f = ImageFont.truetype(JB, 23)
    tw = d.textlength(chip, font=f)
    d.text((58 - tw/2, winY+9), chip, font=f, fill=255)
    ja(104, winY+2, "残使用量", 26)
    if pct is not None:
        jb(104, winY+36, pct, 34.5)
        pw = len(pct) * 34.5
        if warn: ja(104 + pw + 18, winY+52, warn, 20)
    d.rounded_rectangle([104, winY+108, 324, winY+124], radius=7, outline=0)
    if pct:
        v = int(pct.rstrip('%'))
        d.rounded_rectangle([106, winY+110, 106 + 216*v//100, winY+122], radius=5, fill=0)
    d.line([340, winY+4, 340, winY+132], fill=0)
    paste("icon_refresh.png", 356, winY+2)
    ja(390, winY+4, "回復日時", 20)
    jb(356, winY+38, date, 14)
    jb(356, winY+64, time_, 21.85)
    ja(356, winY+106, "あと", 20)
    jb(396, winY+108, " " + eta, 13.3)

def provider(topY, icon, name, sub, w1, w2):
    paste(icon, 26, topY+4)
    d.line([92, topY+6, 92, topY+62], fill=0)
    jb(104, topY+6, name, 16.8)
    jb(104, topY+36, sub, 14)
    window(topY+70, "5h", *w1)
    window(topY+218, "week", *w2)

paste("icon_terminal.png", 24, 10)
jb(88, 16, "AI CLI Quota Monitor", 16)
jb(88, 50, "agy-cli / codex-cli", 14)
jb(516, 38, "03:18", 28.75, anchor="ra")
jb(88, 76, "2026-11-27 Fri", 14)
d.line([0, 104, W, 104], fill=0)
provider(104, "icon_google.png", "Google Antigravity CLI", "(agy-cli) - Gemini",
         ("91%", "", "11/27 Fri", "04:58", "1h 40m"), ("86%", "", "12/03 Thu", "18:58", "6d 15h"))
d.line([0, 478, W, 478], fill=0)
provider(478, "icon_openai.png", "OpenAI Codex CLI", "(codex-cli)",
         ("100%", "", "11/27 Fri", "08:17", "4h 59m"), ("100%", "", "12/03 Thu", "21:03", "6d 17h"))
d.line([0, 852, W, 852], fill=0)
paste("icon_wifi.png", 24, 892)
jb(56, 898, "MQTT OK", 12.6)
d.line([192, 866, 192, 946], fill=0)
ja(210, 896, "更新", 20)
jb(250, 898, " 11-27 03:17", 11.9)
d.line([398, 866, 398, 946], fill=0)
paste("icon_battery_2.png", 410, 894)
jb(464, 898, "56%", 12.6)
out = os.path.join(ROOT, "assets", "preview-v9-540x960.png")
img.save(out)
print("saved", out)
