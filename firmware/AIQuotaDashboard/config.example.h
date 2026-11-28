// config.example.h - このファイルを config.h にコピーして実値を入れる。config.h は Git に含めない。
// 認証情報は平文で記述する (所有者決定 2026-11-27: 暗号化は行わない)。
#pragma once
#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define MQTT_HOST "192.168.1.100"
#define MQTT_PORT 1883
#define MQTT_USER "YOUR_MQTT_USER"
#define MQTT_PASSWORD "YOUR_MQTT_PASSWORD"
// デスク在席トピック (ON=在席 / OFF=不在)。在席連動を使わない場合は、実在しないトピック名のままにすれば通常動作する
#define PRESENCE_TOPIC "your/presence/topic"
// 表示回転: PaperS3 は 0 が縦向き (540x960)。1 にすると横向きになることを実機写真で確認済み
#define DISPLAY_ROTATION 0
