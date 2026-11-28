#!/usr/bin/env python3
"""UDEV Gothic Bold から、ダッシュボードで使う日本語グリフだけを抜き出した
1bpp ビットマップフォントヘッダ (udev_subset.h) を生成する。
ライセンス: UDEV Gothic は OFL-1.1 (JetBrains Mono + BIZ UDゴシック)。
生成物は 26px / 20px の2サイズ、全角グリフのみ (advance = size)。"""
import os
from PIL import Image, ImageDraw, ImageFont

FONT = os.environ.get("UDEV_BOLD", "/tmp/fonts/UDEVGothic_v2.2.0/UDEVGothic-Bold.ttf")
# 画面で使う日本語文字列から集めた必要グリフ
CHARS = "残使用量回復日時更新あと注意警告認証エラー取得失敗古いデータ未提供不明済利用状況週パワープランリセットークンり億約分"
SIZES = [26, 20]

def build(size):
    font = ImageFont.truetype(FONT, size)
    glyphs = []  # (codepoint, bytes)
    total = 0
    for ch in CHARS:
        img = Image.new("L", (size, size), 0)
        d = ImageDraw.Draw(img)
        d.text((0, 0), ch, font=font, fill=255)
        px = img.load()
        rows = []
        for y in range(size):
            bits = 0; n = 0; row = bytearray()
            for x in range(size):
                bits = (bits << 1) | (1 if px[x, y] > 127 else 0); n += 1
                if n == 8: row.append(bits); bits = 0; n = 0
            if n: row.append(bits << (8 - n))
            rows.append(bytes(row))
        data = b"".join(rows)
        glyphs.append((ord(ch), total, len(data)))
        total += len(data)
        yield_data = data
        glyphs[-1] = (ord(ch), glyphs[-1][1], len(data), yield_data)
    return glyphs

out = []
out.append("// udev_subset.h - 自動生成 (scripts/make_subset_font.py)")
out.append("// UDEV Gothic Bold (JetBrains Mono + BIZ UD Gothic, OFL-1.1) の必要グリフ・サブセット")
out.append("#pragma once")
out.append("#include <Arduino.h>")
out.append("struct SubsetGlyph { uint32_t codepoint; uint16_t offset; };")
for size in SIZES:
    glyphs = build(size)
    bmp = bytearray()
    entries = []
    for cp, off, ln, data in glyphs:
        entries.append((cp, len(bmp)))
        bmp += data
    out.append(f"static const uint8_t UDEV_BMP_{size}[] PROGMEM = {{")
    for i in range(0, len(bmp), 16):
        out.append("  " + ",".join(str(b) for b in bmp[i:i+16]) + ",")
    out.append("};")
    out.append(f"static const SubsetGlyph UDEV_GLYPHS_{size}[] = {{")
    for cp, off in entries:
        out.append(f"  {{0x{cp:04X}, {off}}},")
    out.append("};")
    out.append(f"static constexpr int UDEV_N_{size} = {len(entries)};")
    out.append(f"static constexpr int UDEV_BYTES_PER_GLYPH_{size} = {glyphs[0][2]};")
path = os.path.join(os.path.dirname(__file__), "..", "firmware", "AIQuotaDashboard", "udev_subset.h")
open(os.path.abspath(path), "w").write("\n".join(out) + "\n")
print("saved", os.path.abspath(path), "glyphs:", len(CHARS))
