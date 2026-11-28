# AI Quota Dashboard

[English](README.md) | [日本語](README.ja.md)

AI コマンドラインツール（Google Antigravity CLI `agy` と OpenAI Codex CLI）の残使用量を、**M5Stack PaperS3** の電子ペーパーに表示するデスク用ダッシュボードです。パソコンを開かなくても、ひと目で「どちらの AI に仕事を渡せるか」が分かります。

## 仕組み

1. macOS 上の小さな Collector プログラムが、5分ごとに CLI へローカルで問い合わせます。この問い合わせで推論リクエストは消費されません。
2. Collector は残量（%）と次のリセット時刻を MQTT ブローカーへ Publish します（QoS 1、retained）。
3. PaperS3 がブローカーを購読し、4.7インチ電子ペーパー（540 x 960、縦向き）に表示します。
4. オプションの補助スクリプトが、第3のフィード（Muse の利用状況）を Publish し、追加のスライドとして表示します。

PaperS3 自体は Google / OpenAI の認証情報を一切持ちません。

![PaperS3 の一覧表示](assets/device-photo-v10-5-slide0.jpg)

*一覧表示：両 CLI の残量、回復日時、接続とバッテリーの状態。*

**動作動画:** [YouTube で実際の動作を見る](https://www.youtube.com/watch?v=yJi-SfiTxCM)

## 特長

- **4枚のスライド** — 両 CLI の一覧、agy 詳細、Codex 詳細、Muse 利用状況 — が8秒ごとに自動で切り替わります
- **タッチ操作** — 左スワイプで次へ、右スワイプで前へ。タッチでスライドを固定（最大15分）、ダブルタップで自動スライドに復帰します
- **在席連動の更新制御** — 在席トピック（デスクの人感センサーなど）を購読し、不在の間はスライド回転と定期再描画を止めて電子ペーパーの描画回数を抑えます。在席に戻ると自動で再開します
- **正直な数値** — 残量%は「100%＝未使用、0%＝使い切り」と定義。CLI が提供しない値は推測で補わず「未提供」と表示し、データが15分以上古くなると STALE を表示します
- **警告レベル** — 50 / 20 / 10 / 0% のしきい値で、低残量の強調表示が変わります
- **電子ペーパーへの配慮** — 再描画は変化があったときだけ行い、残像対策として10回に1回フルリフレッシュします
- **microSD へのログ** — 受信したクォータとバッテリー電圧（1分ごと）を、本体の microSD へ月別 CSV で蓄積します。将来のリコメンド機能の材料です
- **バッテリーケア** — 本体では充電を制御できないため、手動の抜き挿し運用を支援します。電圧が下がるとフッターのバッテリー欄が反転表示になり、在席中に限り、充電が必要なときと充電が完了したときにブザーで知らせます

## ハードウェア

- M5Stack PaperS3（ESP32-S3R8、4.7インチ タッチ電子ペーパー、960 x 540、16階調グレースケール、バッテリー 1800mAh）
- Mac と PaperS3 の両方から届く MQTT ブローカー
- `agy` と `codex` の CLI が動く Mac

## リポジトリ構成

- `firmware/AIQuotaDashboard/` — PaperS3 用 Arduino スケッチ
- `collector/` — macOS 用 Collector（Python 3.12+、paho-mqtt）
- `muse-publisher/` — Muse 利用状況フィードを MQTT へ Publish する補助スクリプト
- `mqtt/quota.schema.json` — MQTT ペイロードのスキーマ（v1）
- `docs/` — セットアップと運用のメモ

## セットアップ

### ファームウェア

1. `firmware/AIQuotaDashboard/config.example.h` を同じフォルダに `config.h` としてコピーします。
2. `config.h` に Wi-Fi の認証情報、MQTT ブローカー、在席トピックを記入します。このファイルは Git 管理外で、**ビルドに必須**です（無いとコンパイルエラーになります）。実値がコードに入ることはありません。
3. Arduino IDE または arduino-cli でビルドして書き込みます。FQBN: `m5stack:esp32:m5stack_papers3`。

### Collector

1. `collector/config.example.toml` を `config.toml` にコピーし、CLI のパスと MQTT 設定を自分の環境に合わせます。
2. `collector/collector.py` を実行します。5分ごとに Publish します。

## サードパーティ素材

本プロジェクトは、第三者のフォント（UDEV Gothic、JetBrains Mono。いずれも SIL Open Font License 1.1）と、ブランドロゴ（Google の「G」ロゴ、OpenAI のロゴ。いずれも各権利者の商標で、サービス識別のためにのみ使用）を使っています。詳細は [NOTICE.md](NOTICE.md) を参照してください。

## ライセンス

MIT License — [LICENSE](LICENSE) を参照してください。

Copyright (c) 2026 omiya-bonsai
