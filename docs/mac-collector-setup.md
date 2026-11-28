# Mac Collector セットアップ手順 (所有者作業)

前提: 共有フォルダ (m5stack) の `collector/` 一式を Mac にコピー済みにすること。
配置先は `/Users/YOUR_USERNAME/ai-quota-dashboard/collector/` を想定する。

## 1. 設定ファイルを作る
```bash
cd /Users/YOUR_USERNAME/ai-quota-dashboard/collector
cp config.example.toml config.toml
```
config.toml を開き、mqtt_user / mqtt_password にブローカーの認証情報を記入する
(mqtt_host は 192.168.1.100、agy_path は /Users/YOUR_USERNAME/.local/bin/agy のままでよい)。
記入後に権限を絞る:
```bash
chmod 600 config.toml
```

## 2. 依存ライブラリ
```bash
/usr/bin/python3 -m pip install --user "paho-mqtt>=2.1"
```

## 3. ドライラン (Publish しない確認)
```bash
/usr/bin/python3 collector.py --config config.toml --once --dry-run
```
agy と codex の両方について、正規化された JSON が表示されれば成功。
片方が fetch_error でも、もう片方が表示されれば切り分けは次の段階で行う。

## 4. 1回だけ Publish する
```bash
/usr/bin/python3 collector.py --config config.toml --once
```
PaperS3 の表示が TEST DATA から実データ (MQTT OK) に変われば成功。

## 5. 常駐化 (launchd、5分間隔)
```bash
cp launchd/com.quotadashboard.collector.plist ~/Library/LaunchAgents/
launchctl load ~/Library/LaunchAgents/com.quotadashboard.collector.plist
```
停止するとき:
```bash
launchctl unload ~/Library/LaunchAgents/com.quotadashboard.collector.plist
```
ログは collector.log / collector.err.log に出る。
