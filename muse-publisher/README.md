# muse-publisher

Muse の利用状況を PaperS3 (slide[3]) へ届けるための送信スクリプト置き場。

- `publish_muse.py`: Pi 上で実行する。引数の JSON を MQTT トピック `ai/quota/v1/muse` へ
  QoS 1 / retained で Publish し、retained を読み戻して検証する。
- 認証情報は PaperS3 スケッチの config.h (`/srv/m5stack/AIQuotaDashboard-build/AIQuotaDashboard/config.h`)
  から機械的に読むだけで、標準出力には出さない。
- Pi 上の配置先: `/srv/m5stack/muse-publisher/publish_muse.py`
- 定期実行は Muse の cron「muse-quota-publish」(1時間間隔) が、利用状況の取得から
  ペイロード作成、Pi への転送と実行までを行う。
