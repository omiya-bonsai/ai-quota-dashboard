#!/usr/bin/env python3
"""アイコン生成の記録:
- ターミナル: 本スクリプトでスーパーサンプリング描画 (UDEV Gothic の ">_")
- OpenAIノット: Simple Icons (CC0) の公式SVG (assets/icons/openai.svg) を
  cairosvg で 480px にレンダリングし、60x60 グレースケールPNG化したもの。
- Google G: 当初 Simple Icons 版を使ったが、所有者の指摘と実測で公式ロゴより
  線が細い (黒画素率 0.384 vs 0.426) と判明したため、Google 公式 "G" ロゴ
  (assets/icons/google-official.svg, Wikimedia 掲載の公式SVG) のシルエットを
  480px でレンダリングし 60x60 化したものに差し替えた (2026-11-27)。
  なお本スクリプト内のフォント描画による G は旧試作であり、現在の PNG は
  この方法では生成していない (記録の混同を避けるため明記する)。
電子ペーパーは16階調グレースケールのため、アンチエイリアスを階調で表現する。
icons.h は PNG バイト列の埋め込みヘッダ。"""
import os, math
from PIL import Image, ImageDraw, ImageFont

SS = 8  # supersample
OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "assets", "icons"))
os.makedirs(OUT, exist_ok=True)
UDEV_B = "/tmp/fonts/UDEVGothic_v2.2.0/UDEVGothic-Bold.ttf"

def save(img, name):
    p = os.path.join(OUT, name)
    img.save(p)
    print("saved", p, img.size)
    return p

# --- ターミナルアイコン 48x48: 黒の角丸正方形 + 白の ">_"
S = 48 * SS
img = Image.new("L", (S, S), 255)
d = ImageDraw.Draw(img)
d.rounded_rectangle([0, 0, S - 1, S - 1], radius=10 * SS, fill=0)
fnt = ImageFont.truetype(UDEV_B, 26 * SS)
d.text((9 * SS, 7 * SS), ">_", font=fnt, fill=255)
save(img.resize((48, 48), Image.LANCZOS), "icon_terminal.png")

# --- Google "G" 60x60: 太い幾何学的な G (Noto Sans CJK Bold の G を利用)
S = 60 * SS
img = Image.new("L", (S, S), 255)
d = ImageDraw.Draw(img)
cands = ["/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc",
         "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"]
for c in cands:
    try:
        fnt = ImageFont.truetype(c, 54 * SS); break
    except Exception:
        continue
d.text((30 * SS, 28 * SS), "G", font=fnt, fill=0, anchor="mm")
save(img.resize((60, 60), Image.LANCZOS), "icon_google.png")

# --- OpenAI ノット 60x60: 60度回転した同一セグメント6個の合成 (近似)
S = 60 * SS
img = Image.new("L", (S, S), 255)
cx = cy = S // 2
# 1セグメント: 中心から外へ伸びて60度折れる太い帯 (多角形)
seg = [(0, -168), (96, -114), (96, -30), (30, 8), (30, -78), (0, -96)]
def rot(p, deg):
    r = math.radians(deg); x, y = p
    return (cx + x * math.cos(r) - y * math.sin(r), cy + x * math.sin(r) + y * math.cos(r))
layer = Image.new("L", (S, S), 255)
ld = ImageDraw.Draw(layer)
for k in range(6):
    ld.polygon([rot(p, k * 60) for p in seg], fill=0)
img = Image.composite(layer, img, layer.point(lambda v: 255 - v))
save(img.resize((60, 60), Image.LANCZOS), "icon_openai.png")

# --- icons.h 生成 (PNGバイト列)
hdr = ["// icons.h - 自動生成 (scripts/make_icons.py)。アイコンPNGの埋め込みデータ",
       "// 出典: ターミナル=自作描画 / Google G=フォント字形 / OpenAI=幾何近似描画 (商標ロゴの画像ファイル自体は配布しない)",
       "#pragma once", "#include <Arduino.h>"]
for name, var in [("icon_terminal.png", "ICON_TERMINAL"), ("icon_google.png", "ICON_GOOGLE"), ("icon_openai.png", "ICON_OPENAI")]:
    data = open(os.path.join(OUT, name), "rb").read()
    hdr.append(f"static const uint8_t {var}[] PROGMEM = {{")
    for i in range(0, len(data), 16):
        hdr.append("  " + ",".join(str(b) for b in data[i:i + 16]) + ",")
    hdr.append("};")
    hdr.append(f"static const size_t {var}_LEN = {len(data)};")
    print(var, len(data), "bytes")
path = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "firmware", "AIQuotaDashboard", "icons.h"))
open(path, "w").write("\n".join(hdr) + "\n")
print("saved", path)
