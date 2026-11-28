# OPERATIONS — AI Quota Dashboard 運用ドキュメント

最終更新: 2026-11-27

## 全体構成
- Mac Studio 上の Collector が agy / Codex の利用枠を5分間隔で取得する。
- 既存 MQTT ブローカー (192.168.1.100:1883、認証あり) へ QoS 1 / retained で Publish する。
- PaperS3 (ファームウェア v8) が購読し、電子ペーパーに表示する。15分間データが来なければ STALE 表示。
- トピック: `ai/quota/v1/agy` / `ai/quota/v1/codex` / `ai/quota/v1/collector/status`

## Mac Collector
配置: `/Users/YOUR_USERNAME/ai-quota-dashboard/collector/`

### 実行環境 (重要)
- Mac 標準の `/usr/bin/python3` は 3.9.6 で動作しない (tomllib 等が必要)。
- uv で導入した Python 3.12.8 と、プロジェクト内の `.venv` (paho-mqtt 2.2.0) を使う。
- 設定は `config.toml` (権限 600)。ブローカーの認証情報を含むため Git には入れない (.gitignore 済み)。
- agy は絶対パス (/Users/YOUR_USERNAME/.local/bin/agy)、codex も絶対パス (/opt/homebrew/bin/codex) で指定する。
  codex は node 製のため、実行環境の PATH に /opt/homebrew/bin が必要。

### 常駐方式: tmux (launchd は使わない)
Collector は tmux セッション `quota` で常駐する。

- 起動 (Mac 再起動後もこのコマンドで再開する):
  ```zsh
  cd ~/ai-quota-dashboard/collector
  tmux new-session -d -s quota ".venv/bin/python -u collector.py --config config.toml >> collector-tmux.log 2>&1"
  ```
- 状態確認: `tmux ls` / ログ確認: `tail -n 20 ~/ai-quota-dashboard/collector/collector-tmux.log`
  (正常時は5分ごとに `published: agy=ok, codex=ok` の行が増える)
- セッションに入る: `tmux attach -t quota` (抜けるときは Ctrl+b の後に d)
- 停止: `tmux kill-session -t quota`
- 注意: Mac を再起動するとセッションは消える。上の起動コマンドで再開すること。

### なぜ launchd ではないのか (経緯)
- launchd から起動した Python は、macOS の「ローカルネットワーク」プライバシー制限により
  ブローカー (192.168.1.100) へ接続できず `OSError: [Errno 65] No route to host` になった。
  手動 (iTerm) 実行では同じ処理が成功するため、制限は launchd 文脈でのみ発生する。
- 制限の解除を試みたが、uv の Python 実行ファイルは設定画面 (プライバシーとセキュリティ →
  ローカルネットワーク) の追加ダイアログで選択できなかった。Finder がこのファイルを
  「書類」と分類するためで、実行権限 (+x) は最初から付いていた (所有者の仮説を検証し否定)。
- launchd 用 plist (collector/launchd/) は PATH 修正込みで残してあるが、現在は使っていない。
- 恒常対策の候補: python.org 版 Python を導入すると、一覧で許可済みの「Python.app」の
  扱いになり launchd でも接続できる可能性がある (未検証)。

### 手動実行 (切り分け用)
```zsh
cd ~/ai-quota-dashboard/collector
.venv/bin/python collector.py --config config.toml --once --dry-run   # 取得だけ (送信しない)
.venv/bin/python collector.py --config config.toml --once             # 1回送信
```

### トラブルシューティング
- `fetch_error` (片方の Provider): その CLI のログイン状態やバージョンを確認する。
  agy は 1.1.11 未満だと /usage が使えないため、Provider 側でバージョンゲートをしている。
- `No route to host`: ローカルネットワーク制限の症状。tmux (iTerm 文脈) で動いているか確認する。
- `env: node: No such file or directory`: codex 用の node が PATH に無い。tmux 起動時は通常起きない。

## PaperS3
- 書き込みは所有者が Mac の Arduino IDE から行う (スケッチは共有フォルダ AIQuotaDashboard-build)。
- config.h は共有フォルダ側のスケッチにのみ存在し、平文で記述する (所有者決定)。Git には含めない。
- 操作: 短いタップ = データ再取得 (再接続)、1秒以上の長押し = 全画面リフレッシュ。
- 表示: 実データ受信中は「MQTT OK」、15分途絶で「STALE」、未受信時は「TEST DATA」(架空値)。
- 時刻は NTP (ntp.nict.jp / pool.ntp.org) で JST 同期する。

## Git 運用 (所有者指示)
- このプロジェクトはローカル Git リポジトリで管理し、節目ごとに Muse がコミットする。
- コミットメッセージは英語プリフィックス + 日本語の件名1行 (+ 必要に応じ日本語の本文)。
- config.h / collector/config.toml / ビルド成果物は .gitignore で除外する。リモートへの push はしない。

## スライドショー (Phase 6)
- スライドは4枚: [0] 総合 / [1] agy 詳細 / [2] Codex 詳細 / [3] Muse 利用状況。
- 8秒ごとに自動遷移する。画面に触れるとそのスライドに最大15分とどまり、その後自動で復帰する。
- スワイプ: 左 = 次のスライド、右 = 前のスライド (端では一周する)。
- slide[3] のデータは Muse が1時間間隔で取得し、Pi 経由で Publish する
  (トピック ai/quota/v1/muse)。取得できるのはプラン名・使用済み%・週間リセット日時のみで、
  残りトークン数は取得手段がないため画面では「未提供」と表示する。
- Pi 側の送信スクリプト: /srv/m5stack/muse-publisher/publish_muse.py
  (認証情報はスケッチの config.h を機械的に読む。手動実行も同じコマンドで可能)


## 利用履歴 (microSD)
- v12 以降、PaperS3 は受信したクォータを microSD に月別 CSV (`/quota-YYYY-MM.csv`) で蓄積します。列は `observed_epoch,provider,pct_5h,pct_week` (残量%、未提供は -1)。
- 画面表示への影響はありません。SD カードを抜いてもダッシュボードは動作します (記録だけ止まります)。
- この履歴は将来のリコメンド機能 (未使用サービスの解約候補、頻繁に枯渇するサービスの増強候補など) の材料です。判定の実装は履歴が貯まってから行います。
