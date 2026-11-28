#!/usr/bin/env python3
"""v9用アイコン追加生成: Wi-Fi / 回復(リフレッシュ) / 電池(5段階) をPNG化する。
所有者指示: イラスト・図は描画でなく画像を使う。スーパーサンプリングで階調を付ける。"""
import os
from PIL import Image, ImageDraw

OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "assets", "icons"))
os.makedirs(OUT, exist_ok=True)
SS = 8

def finish(img, size, name):
    img.resize(size, Image.LANCZOS).save(os.path.join(OUT, name))
    print("saved", name, size)

# --- Wi-Fi 26x26: 3本の弧 + 点
S = 26 * SS
img = Image.new("L", (S, S), 255)
d = ImageDraw.Draw(img)
cx, by = S // 2, int(S * 0.86)
for r in (int(S * 0.78), int(S * 0.55), int(S * 0.32)):
    d.arc([cx - r, by - r, cx + r, by + r], start=225, end=315, fill=0, width=int(S * 0.11))
d.ellipse([cx - int(S*0.07), by - int(S*0.07), cx + int(S*0.07), by + int(S*0.07)], fill=0)
finish(img, (26, 26), "icon_wifi.png")

# --- 回復マーク 26x26: 円弧 + 矢じり
S = 26 * SS
img = Image.new("L", (S, S), 255)
d = ImageDraw.Draw(img)
m = int(S * 0.16)
d.arc([m, m, S - m, S - m], start=-60, end=230, fill=0, width=int(S * 0.13))
# 矢じり (弧の終端=230度方向ではなく開始側 -60度付近に付ける: 終端は start=-60 の点)
import math
ang = math.radians(-60)
ex, ey = S/2 + (S/2 - m) * math.cos(ang), S/2 + (S/2 - m) * math.sin(ang)
tx, ty = math.cos(ang + math.pi/2), math.sin(ang + math.pi/2)  # 接線方向
nx, ny = math.cos(ang), math.sin(ang)
L = S * 0.30
p1 = (ex + tx * L * 0.4 + nx * L * 0.55, ey + ty * L * 0.4 + ny * L * 0.55)
p2 = (ex - tx * L * 0.75 + nx * L * 0.28, ey - ty * L * 0.75 + ny * L * 0.28)
p3 = (ex + tx * L * 0.55 - nx * L * 0.45, ey + ty * L * 0.55 - ny * L * 0.45)
d.polygon([p1, p2, p3], fill=0)
finish(img, (26, 26), "icon_refresh.png")

# --- 電池 46x24: 枠+端子+セルN個 (0..4)
W, H = 46 * SS, 24 * SS
for cells in range(5):
    img = Image.new("L", (W, H), 255)
    d = ImageDraw.Draw(img)
    body_w = int(W * 0.88)
    d.rounded_rectangle([SS, SS * 2, body_w, H - SS * 2], radius=SS * 2, outline=0, width=SS * 2)
    d.rectangle([body_w + SS, int(H * 0.32), W - SS, int(H * 0.68)], fill=0)
    cw = (body_w - SS * 6) / 4
    for i in range(cells):
        x0 = SS * 3 + i * (cw + SS)
        d.rectangle([x0, SS * 4, x0 + cw, H - SS * 4], fill=0)
    finish(img, (46, 24), f"icon_battery_{cells}.png")
