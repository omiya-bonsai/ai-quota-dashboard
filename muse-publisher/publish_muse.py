#!/usr/bin/env python3
"""Muse 利用状況を MQTT へ Publish する (Pi 上で実行する)。
認証情報は PaperS3 スケッチの config.h を機械的に読むだけで、標準出力には一切出さない。
使い方: publish_muse.py <payload.json>
"""
import json, re, subprocess, sys

CONFIG_H = "/srv/m5stack/AIQuotaDashboard-build/AIQuotaDashboard/config.h"
TOPIC = "ai/quota/v1/muse"

def read_cfg():
    src = open(CONFIG_H, encoding="utf-8").read()
    cfg = {}
    for key in ("MQTT_HOST", "MQTT_PORT", "MQTT_USER", "MQTT_PASSWORD"):
        m = re.search(rf'#define\s+{key}\s+"([^"]*)"', src)
        if m:
            cfg[key] = m.group(1)
        else:
            m = re.search(rf'#define\s+{key}\s+(\d+)', src)
            if m:
                cfg[key] = m.group(1)
    return cfg

def main():
    payload = open(sys.argv[1], encoding="utf-8").read()
    json.loads(payload)  # 形式チェック
    cfg = read_cfg()
    if not cfg.get("MQTT_HOST"):
        print("publish FAILED: MQTT_HOST not found in config.h"); sys.exit(1)
    base = ["-h", cfg["MQTT_HOST"], "-p", cfg.get("MQTT_PORT", "1883"),
            "-u", cfg["MQTT_USER"], "-P", cfg["MQTT_PASSWORD"]]
    r = subprocess.run(["mosquitto_pub", *base, "-t", TOPIC, "-q", "1", "-r", "-m", payload],
                       capture_output=True, text=True, timeout=20)
    if r.returncode != 0:
        print("publish FAILED:", r.stderr.strip()[:200]); sys.exit(1)
    # retained を読み戻して検証する
    r = subprocess.run(["mosquitto_sub", *base, "-t", TOPIC, "-C", "1", "-W", "5"],
                       capture_output=True, text=True, timeout=15)
    got = json.loads(r.stdout)
    print("published & verified:", got.get("plan"), "used", got.get("used_percent"),
          "remaining", got.get("limits", {}).get("weekly", {}).get("remaining_percent"))

if __name__ == "__main__":
    main()
