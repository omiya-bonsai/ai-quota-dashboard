#!/usr/bin/env python3
"""Codex App Server の利用枠取得を確認するワンショットスクリプト (Macで実行する)。
`codex app-server` を stdio で起動し、initialize -> initialized -> account/rateLimits/read
を行い、結果から accountId 等の識別子を取り除いて表示する。認証情報は読み取らない。
使い方: python3 codex_probe.py [codexのパス]
"""
import json
import subprocess
import sys

CODEX = sys.argv[1] if len(sys.argv) > 1 else "codex"


def strip_ids(obj):
    if isinstance(obj, dict):
        return {k: strip_ids(v) for k, v in obj.items() if k not in ("accountId",)}
    if isinstance(obj, list):
        return [strip_ids(v) for v in obj]
    return obj


def main():
    try:
        proc = subprocess.Popen([CODEX, "app-server"], stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, text=True)
    except FileNotFoundError:
        print(f"codex が見つかりません: {CODEX} (which codex の結果を教えてください)")
        return
    def send(obj):
        proc.stdin.write(json.dumps(obj) + "\n")
        proc.stdin.flush()

    def read_until(want_id):
        while True:
            line = proc.stdout.readline()
            if not line:
                raise RuntimeError("app-server が応答せず終了しました")
            msg = json.loads(line)
            if msg.get("id") == want_id:
                return msg

    try:
        send({"jsonrpc": "2.0", "id": 1, "method": "initialize",
              "params": {"clientInfo": {"name": "ai-quota-probe", "version": "0.1"}}})
        read_until(1)
        send({"jsonrpc": "2.0", "method": "initialized", "params": {}})
        send({"jsonrpc": "2.0", "id": 2, "method": "account/rateLimits/read", "params": {}})
        resp = read_until(2)
        print(json.dumps(strip_ids(resp), ensure_ascii=False, indent=1))
    finally:
        proc.terminate()


if __name__ == "__main__":
    main()
