"""Codex Provider (Phase 2)
取得: `codex app-server` (stdio JSON-RPC) の account/rateLimits/read。
実測で確認済み (2026-11-27, 所有者Mac): rateLimits.primary/secondary が返り、
各 window は usedPercent / windowDurationMins / resetsAt (Unix秒) を持つ。
**window の同定は名前 (primary/secondary) ではなく windowDurationMins で行う**
(300=5時間枠, 10080=週次枠)。公開事例では primary が週次だった例があり、
所有者環境では primary=300 / secondary=10080 だった。名前依存は誤表示の原因になる。
remaining_percent = 100 - usedPercent。
"""
import json
import subprocess
from datetime import datetime, timezone, timedelta

JST = timezone(timedelta(hours=9))
WINDOW_MAP = {300: "5h", 10080: "weekly"}


def fetch_rate_limits(codex_path: str = "codex", timeout: int = 30) -> dict:
    proc = subprocess.Popen([codex_path, "app-server"], stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE, text=True)
    def send(obj):
        proc.stdin.write(json.dumps(obj) + "\n")
        proc.stdin.flush()

    def read_until(want_id):
        while True:
            line = proc.stdout.readline()
            if not line:
                raise RuntimeError("codex app-server が応答せず終了しました")
            msg = json.loads(line)
            if msg.get("id") == want_id:
                return msg

    try:
        send({"jsonrpc": "2.0", "id": 1, "method": "initialize",
              "params": {"clientInfo": {"name": "ai-quota-collector", "version": "0.1"}}})
        read_until(1)
        send({"jsonrpc": "2.0", "method": "initialized", "params": {}})
        send({"jsonrpc": "2.0", "id": 2, "method": "account/rateLimits/read", "params": {}})
        resp = read_until(2)
        if "error" in resp:
            raise RuntimeError(f"rateLimits/read error: {resp['error']}")
        return resp["result"]["rateLimits"]
    finally:
        proc.terminate()


def _jst_iso(unix_sec) -> str:
    return datetime.fromtimestamp(int(unix_sec), tz=timezone.utc).astimezone(JST).isoformat(timespec="seconds")


def normalize(rate_limits: dict, observed_at: str = "") -> dict:
    limits = {"5h": None, "weekly": None}
    for key in ("primary", "secondary"):
        w = rate_limits.get(key)
        if not w:
            continue
        name = WINDOW_MAP.get(w.get("windowDurationMins"))
        if name is None:
            continue  # 未知の長さの window は推測で表示しない
        limits[name] = {
            "remaining_percent": 100 - int(w["usedPercent"]),
            "reset_at": _jst_iso(w["resetsAt"]) if w.get("resetsAt") else None,
        }
    if rate_limits.get("rateLimitReachedType"):
        status = "rate_limited"
    elif any(v and v["remaining_percent"] == 0 for v in limits.values()):
        status = "exhausted"
    elif all(v is None for v in limits.values()):
        status = "not_provided"
    else:
        status = "ok"
    return {"schema_version": 1, "provider": "codex", "quota_group": None,
            "observed_at": observed_at, "status": status, "limits": limits}
