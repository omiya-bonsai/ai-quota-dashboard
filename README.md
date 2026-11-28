# AI Quota Dashboard

[English](README.md) | [日本語](README.ja.md)

A desk dashboard on the **M5Stack PaperS3** e-paper display that shows the remaining usage quota of AI command-line tools — Google Antigravity CLI (`agy`) and OpenAI Codex CLI — so you can decide which AI to hand work to at a glance, without opening your computer.

## How it works

1. A small collector program on macOS queries the CLIs locally every 5 minutes. The queries do not consume inference requests.
2. The collector publishes the remaining quota (%) and the next reset time to an MQTT broker (QoS 1, retained).
3. The PaperS3 subscribes to the broker and renders the data on its 4.7" e-paper display (540 x 960, portrait).
4. An optional helper script publishes a third feed (Muse usage) that is shown as an additional slide.

The PaperS3 itself holds no Google or OpenAI credentials.

![PaperS3 showing the combined quota view](assets/device-photo-v10-5-slide0.jpg)

*The combined view: remaining quota for both CLIs, next reset times, connection and battery status.*

**Demo video:** [Watch the dashboard in operation on YouTube](https://www.youtube.com/watch?v=yJi-SfiTxCM)

## Features

- **4 slides** — combined view, agy detail, Codex detail, and Muse usage — auto-advancing every 8 seconds
- **Touch navigation** — swipe left for the next slide, right for the previous; touch to hold a slide (up to 15 minutes); double-tap to resume auto-advance
- **Presence-aware updates** — the device subscribes to a presence topic (e.g. from a desk sensor). While you are away, slide rotation and periodic redraws pause, reducing e-paper refresh wear; they resume as soon as you return
- **Honest numbers** — remaining % is defined as 100% = unused, 0% = exhausted. Values the CLIs do not provide are shown as unavailable, never invented. A STALE indicator appears when data is older than 15 minutes
- **Warning levels** — thresholds at 50 / 20 / 10 / 0% change how low values are emphasized
- **E-paper care** — redraws happen only on change, with a full refresh every 10 draws to limit ghosting
- **Logging to microSD** — received quota samples and the battery voltage (once a minute) are appended to monthly CSV files on the device's microSD card, as material for future usage recommendations
- **Battery care** — the device cannot control its own charging, so it supports a manual plug-in routine instead: the footer battery area inverts when the voltage runs low, and the buzzer beeps (only while you are at your desk) when charging is needed and again when charging completes

## Hardware

- M5Stack PaperS3 (ESP32-S3R8, 4.7" touch e-paper, 960 x 540, 16-level grayscale, 1800 mAh battery)
- An MQTT broker reachable from both the Mac and the PaperS3
- A Mac running the `agy` and `codex` CLIs

## Repository layout

- `firmware/AIQuotaDashboard/` — Arduino sketch for the PaperS3
- `collector/` — macOS collector (Python 3.12+, paho-mqtt)
- `muse-publisher/` — helper that publishes the Muse usage feed via MQTT
- `mqtt/quota.schema.json` — MQTT payload schema (v1)
- `docs/` — setup and operations notes

## Setup

### Firmware

1. Copy `firmware/AIQuotaDashboard/config.example.h` to `config.h` in the same folder.
2. Fill in your Wi-Fi credentials, MQTT broker, and presence topic in `config.h`. This file is git-ignored and **required** — the sketch does not compile without it, so no real values ever live in the code.
3. Build and flash with the Arduino IDE or arduino-cli. FQBN: `m5stack:esp32:m5stack_papers3`.

### Collector

1. Copy `collector/config.example.toml` to `config.toml` and adjust the CLI paths and MQTT settings.
2. Run `collector/collector.py`. It publishes every 5 minutes.

## Third-party assets

This project uses third-party fonts (UDEV Gothic and JetBrains Mono, under the SIL Open Font License 1.1) and brand logos (the Google "G" logo and the OpenAI logo, trademarks of their respective owners, used only to identify the services). See [NOTICE.md](NOTICE.md) for details.

## License

MIT License — see [LICENSE](LICENSE).

Copyright (c) 2026 omiya-bonsai
