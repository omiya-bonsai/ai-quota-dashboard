#!/bin/sh
# Pi 5 上で実行する再現ビルド。スケッチを共有フォルダへ配置してから実行する。
set -e
FQBN="m5stack:esp32:m5stack_papers3"
SKETCH="/srv/m5stack/AIQuotaDashboard-build/AIQuotaDashboard"
OUT="/srv/m5stack/AIQuotaDashboard-build/out"
mkdir -p "$OUT"
~/bin/arduino-cli compile --fqbn "$FQBN" --output-dir "$OUT" "$SKETCH"
sha256sum "$OUT"/*.bin
