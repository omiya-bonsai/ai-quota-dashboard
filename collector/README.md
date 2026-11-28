# collector/ — Mac 側 Collector (Phase 2 で実装)

Phase 2 実施中。
- agy_provider.py — 実装済み (取得・バージョンゲート・正規化)。実フィクスチャで検証 PASS。
- codex_probe.py — Codex App Server の応答確認用ワンショット (Macで実行)。
- 残り: codex_provider.py / collector.py (MQTT Publish) / config.example.toml / launchd — Codex 応答の照合後に実装。

## launchd plist について (2026-11-28 追記)
- `launchd/com.quotadashboard.collector.plist` はテンプレートです。パス中の `__YOUR_USERNAME__` を自分のユーザー名に置換してから使ってください。
- なお現在の常駐方式は tmux です (launchd は macOS の Local Network 制限で不採用。経緯は docs/OPERATIONS.md)。
