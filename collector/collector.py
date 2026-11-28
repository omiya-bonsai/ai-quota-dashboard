#!/usr/bin/env python3
"""AI Quota Collector (Mac Studio で実行)
5分間隔で agy / Codex の利用枠を取得し、正規化して MQTT へ retained Publish する。
認証情報は扱わない (各CLIの既存ログイン状態を利用し、枠の数値だけを読む)。
使い方:
  python3 collector.py --once --dry-run   # 取得と正規化のみ (Publishしない)
  python3 collector.py --once             # 1回 Publish
  python3 collector.py                    # 5分間隔ループ
設定は config.toml (config.example.toml を参照)。"""
import argparse
import json
import sys
import time
from datetime import datetime, timezone, timedelta

import agy_provider
import codex_provider

JST = timezone(timedelta(hours=9))
TOPICS = {"agy": "ai/quota/v1/agy", "codex": "ai/quota/v1/codex",
          "status": "ai/quota/v1/collector/status"}


def now_jst_iso() -> str:
    return datetime.now(JST).isoformat(timespec="seconds")


def collect(cfg: dict) -> dict:
    """両Providerを取得し、正規化ペイロードとCollector状態を返す。
    片方が失敗しても他方は継続し、失敗側は status を立てて PaperS3 に伝える。"""
    observed = now_jst_iso()
    payloads, errors = {}, {}
    try:
        raw = agy_provider.fetch_usage(cfg["agy_path"])
        payloads["agy"] = agy_provider.normalize(raw, group_name=cfg.get("agy_group", "Gemini Models"),
                                                 observed_at=observed)
    except Exception as e:
        errors["agy"] = str(e)[:120]
        payloads["agy"] = {"schema_version": 1, "provider": "agy",
                           "quota_group": cfg.get("agy_group", "Gemini Models"),
                           "observed_at": observed, "status": "fetch_error",
                           "limits": {"5h": None, "weekly": None}}
    try:
        rl = codex_provider.fetch_rate_limits(cfg["codex_path"])
        payloads["codex"] = codex_provider.normalize(rl, observed_at=observed)
    except Exception as e:
        errors["codex"] = str(e)[:120]
        payloads["codex"] = {"schema_version": 1, "provider": "codex", "quota_group": None,
                             "observed_at": observed, "status": "fetch_error",
                             "limits": {"5h": None, "weekly": None}}
    status = {"schema_version": 1, "collector": "online" if not errors else "degraded",
              "observed_at": observed, "errors": errors}
    payloads["status"] = status
    return payloads


def publish(payloads: dict, cfg: dict):
    import paho.mqtt.client as mqtt
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    if cfg.get("mqtt_user"):
        client.username_pw_set(cfg["mqtt_user"], cfg.get("mqtt_password"))
    client.connect(cfg["mqtt_host"], int(cfg.get("mqtt_port", 1883)), keepalive=30)
    client.loop_start()
    for key, payload in payloads.items():
        client.publish(TOPICS[key], json.dumps(payload, ensure_ascii=False),
                       qos=1, retain=True).wait_for_publish()
    client.loop_stop()
    client.disconnect()


def load_config(path: str) -> dict:
    import tomllib
    with open(path, "rb") as f:
        return tomllib.load(f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--config", default="config.toml")
    ap.add_argument("--once", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--interval", type=int, default=300)
    args = ap.parse_args()
    try:
        cfg = load_config(args.config)
    except FileNotFoundError:
        cfg = {"agy_path": "agy", "codex_path": "codex", "mqtt_host": "127.0.0.1"}
        print(f"config not found ({args.config}); defaults used", file=sys.stderr)
    while True:
        payloads = collect(cfg)
        if args.dry_run:
            print(json.dumps(payloads, ensure_ascii=False, indent=1))
        else:
            publish(payloads, cfg)
            print(f"[{now_jst_iso()}] published: " +
                  ", ".join(f"{k}={v.get('status')}" for k, v in payloads.items() if k != "status"))
        if args.once:
            break
        time.sleep(args.interval)


if __name__ == "__main__":
    main()
