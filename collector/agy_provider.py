"""Antigravity CLI Provider (Phase 2)
取得: `agy -p /usage --output-format json`
実測で確認済み (2026-11-27, agy 1.5.18, 所有者Mac): status=SUCCESS / num_turns=0 / 全トークン0
= 推論を消費しない。データは command.data.groups[]、各 bucket に window ("5h"/"weekly"),
remaining_fraction (0..1), reset_time (UTC, ISO8601) が入る。
安全策: バージョンが 1.1.11 未満の場合は /usage がプロンプトとして解釈され推論を消費する
恐れがあるため、実行前に --version を確認し、未満なら実行しない。
"""
import json
import subprocess
from datetime import datetime, timezone, timedelta

JST = timezone(timedelta(hours=9))
MIN_SAFE_VERSION = (1, 1, 11)


def parse_version(text: str) -> tuple:
    parts = []
    for p in text.strip().split("."):
        num = "".join(c for c in p if c.isdigit())
        parts.append(int(num) if num else 0)
    return tuple(parts[:3])


def check_version(agy_path: str) -> tuple:
    out = subprocess.run([agy_path, "--version"], capture_output=True, text=True, timeout=15)
    return parse_version(out.stdout or out.stderr)


def fetch_usage(agy_path: str, timeout: int = 30) -> dict:
    ver = check_version(agy_path)
    if ver < MIN_SAFE_VERSION:
        raise RuntimeError(f"agy {ver} < {MIN_SAFE_VERSION}: /usage を実行しません (推論消費の恐れ)")
    out = subprocess.run(
        [agy_path, "-p", "/usage", "--output-format", "json"],
        capture_output=True, text=True, timeout=timeout,
    )
    if out.returncode != 0:
        raise RuntimeError(f"agy usage failed rc={out.returncode}: {out.stderr[:200]}")
    return json.loads(out.stdout)


def _to_jst_iso(utc_iso: str) -> str:
    dt = datetime.strptime(utc_iso, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=timezone.utc)
    return dt.astimezone(JST).isoformat(timespec="seconds")


def normalize(raw: dict, group_name: str = "Gemini Models", observed_at: str = "") -> dict:
    """agy の生出力を共通スキーマ (mqtt/quota.schema.json) 形式に正規化する。
    remaining_percent は round(fraction*100) (CLI自身の表示 0.886->89% と一致を確認)。"""
    if raw.get("status") != "SUCCESS":
        return {"schema_version": 1, "provider": "agy", "quota_group": group_name,
                "observed_at": observed_at, "status": "schema_error",
                "limits": {"5h": None, "weekly": None}}
    groups = raw.get("command", {}).get("data", {}).get("groups", [])
    group = next((g for g in groups if g.get("name") == group_name), None)
    if group is None:
        return {"schema_version": 1, "provider": "agy", "quota_group": group_name,
                "observed_at": observed_at, "status": "not_provided",
                "limits": {"5h": None, "weekly": None}}
    limits = {"5h": None, "weekly": None}
    for b in group.get("buckets", []):
        w = b.get("window")
        if w in limits:
            limits[w] = {
                "remaining_percent": round(float(b["remaining_fraction"]) * 100),
                "reset_at": _to_jst_iso(b["reset_time"]) if b.get("reset_time") else None,
            }
    status = "exhausted" if any(v and v["remaining_percent"] == 0 for v in limits.values()) else "ok"
    return {"schema_version": 1, "provider": "agy", "quota_group": group_name,
            "observed_at": observed_at, "status": status, "limits": limits}


def list_groups(raw: dict) -> list:
    return [g.get("name") for g in raw.get("command", {}).get("data", {}).get("groups", [])]
