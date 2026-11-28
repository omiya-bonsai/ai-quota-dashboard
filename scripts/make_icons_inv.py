#!/usr/bin/env python3
"""v13用: フッター反転アラート表示に使う反転アイコンを生成する。
Wi-Fi と電池 (5段階) の既存PNG (白地に黒) を反転し (黒地に白)、
icons.h の末尾へ ICON_WIFI_INV / ICON_BATTERY_*_INV を追記する。"""
import os
from PIL import Image, ImageOps

BASE = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
ICONS = os.path.join(BASE, "assets", "icons")
HDR_PATH = os.path.join(BASE, "firmware", "AIQuotaDashboard", "icons.h")

targets = [("icon_wifi.png", "icon_wifi_inv.png", "ICON_WIFI_INV")]
for n in range(5):
    targets.append((f"icon_battery_{n}.png", f"icon_battery_{n}_inv.png", f"ICON_BATTERY_{n}_INV"))

lines = ["", "// ---- v13: フッター反転アラート用 (黒地に白) ----"]
for src, dst, var in targets:
    img = Image.open(os.path.join(ICONS, src)).convert("L")
    ImageOps.invert(img).save(os.path.join(ICONS, dst))
    data = open(os.path.join(ICONS, dst), "rb").read()
    lines.append(f"static const uint8_t {var}[] PROGMEM = {{")
    for i in range(0, len(data), 16):
        lines.append("  " + ",".join(str(b) for b in data[i:i + 16]) + ",")
    lines.append("};")
    lines.append(f"static const size_t {var}_LEN = {len(data)};")
    print(var, len(data), "bytes")
lines.append("static const uint8_t* const ICON_BATTERY_INV[5] = {ICON_BATTERY_0_INV, ICON_BATTERY_1_INV, ICON_BATTERY_2_INV, ICON_BATTERY_3_INV, ICON_BATTERY_4_INV};")
lines.append("static const size_t ICON_BATTERY_INV_LEN[5] = {ICON_BATTERY_0_INV_LEN, ICON_BATTERY_1_INV_LEN, ICON_BATTERY_2_INV_LEN, ICON_BATTERY_3_INV_LEN, ICON_BATTERY_4_INV_LEN};")

with open(HDR_PATH, "a") as f:
    f.write("\n".join(lines) + "\n")
print("appended to", HDR_PATH)
