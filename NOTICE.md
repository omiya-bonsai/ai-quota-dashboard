# Third-Party Assets / サードパーティ素材について

This project uses third-party fonts and brand logos. They are **not** covered
by this project's MIT License; each remains under its own license or rights.
Details are listed below.

本プロジェクトは、第三者のフォントとブランドロゴを使用しています。これらは
本プロジェクトの MIT License の対象ではなく、それぞれのライセンス・権利に
従います。詳細は以下のとおりです。

## Fonts (SIL Open Font License 1.1)

### UDEV Gothic (v2.2.0, Bold)

- Files: `assets/fonts/UDEVGothic-Bold.ttf`, and the derived subset font in
  `firmware/AIQuotaDashboard/udev_subset.h`. The terminal icon's ">_" glyphs
  are also rendered from this font.
- UDEV Gothic is a composite font made from JetBrains Mono, BIZ UDGothic and
  Nerd Fonts glyphs.
- Copyright 2022 Yuko Otawara (UDEV Gothic)
- Copyright 2020 The JetBrains Mono Project Authors (JetBrains Mono)
- Copyright 2022 The BIZ UDGothic Project Authors (BIZ UDGothic)
- Copyright (c) 2014, Ryan L McIntyre (Nerd Fonts)
- License: SIL Open Font License 1.1 — full text in
  [assets/fonts/OFL-1.1.txt](assets/fonts/OFL-1.1.txt)

### JetBrains Mono

- Files: `firmware/AIQuotaDashboard/JetBrainsMonoBold12.h`,
  `JetBrainsMonoBold14.h`, `JetBrainsMonoBold16.h`, `JetBrainsMonoBold20.h`
  (bitmap fonts converted from the TTF; the 14 pt and 20 pt versions derive
  from the Nerd Fonts build of JetBrains Mono).
- Copyright 2020 The JetBrains Mono Project Authors
- Copyright (c) 2014, Ryan L McIntyre (Nerd Fonts)
- License: SIL Open Font License 1.1 — full text in
  [assets/fonts/OFL-1.1.txt](assets/fonts/OFL-1.1.txt)

## Brand logos (trademarks)

The following logos are trademarks of their respective owners. They are used
only to identify the corresponding service on the dashboard display. This
project is not affiliated with, sponsored, or endorsed by the owners.

以下のロゴは各権利者の商標です。ダッシュボード上で対応するサービスを
識別するためだけに使用しています。本プロジェクトは各権利者と提携・
後援・推奨の関係にありません。

### Google "G" logo

- Files: `assets/icons/google-official.svg` (the official multi-color "G"
  logo, obtained via Wikimedia Commons), rendered as grayscale silhouette
  PNGs in `assets/icons/icon_google.png`, `icon_google_big.png` and embedded
  in `firmware/AIQuotaDashboard/icons.h`.
- Google and the "G" logo are trademarks of Google LLC.

### OpenAI logo

- Files: `assets/icons/openai.svg` (icon data from Simple Icons,
  https://simpleicons.org, released under CC0 1.0), rendered as PNGs in
  `assets/icons/icon_openai.png`, `icon_openai_big.png` and embedded in
  `firmware/AIQuotaDashboard/icons.h`.
- The OpenAI name and logo are trademarks of OpenAI.

## Libraries (build-time dependencies, not bundled in this repository)

These libraries are fetched by the Arduino library manager at build time and
are not copied into this repository. They are listed for completeness.

- M5Unified / M5GFX — MIT License, Copyright (c) M5Stack
- ArduinoJson — MIT License, Copyright (c) Benoit Blanchon
- PubSubClient — MIT License, Copyright (c) Nick O'Leary

## Original assets

The Wi-Fi, refresh and battery icons were drawn programmatically for this
project. The device photographs are the project owner's own works.
