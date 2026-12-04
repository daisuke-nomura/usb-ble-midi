# Yamaha P-225 USB-MIDI to BLE-MIDI Bridge (M5Stack AtomS3 Lite)

[ヤマハ P-225](https://jp.yamaha.com/musical-instruments/pianos/products/p-series/p-225/) の `USB TO HOST`（USB-MIDI）出力を、[M5Stack AtomS3 Lite](https://docs.m5stack.com/ja/core/AtomS3-Lite)（ESP32-S3FN8）のネイティブ USB Host 機能で受信し、BLE-MIDI としてスマホ・タブレット・PC へ無線送信する双方向ブリッジプロジェクトです。

## 同梱ファイル

- `platformio.ini` — PlatformIO（pioarduino 55.03.311 / `arduino-esp32` 3.3.11、ESP32_Host_MIDI 7.3.1）用ビルド設定
- `src/main.cpp` — PlatformIO 用ファームウェアソースコード
- `arduino/yamaha_p225_ble_midi/yamaha_p225_ble_midi.ino` — Arduino IDE 用スケッチ（`src/main.cpp` と同一内容）
- `HANDOFF.md` — 技術調査結果・電源配線・注意点・今後の検証項目をまとめた引き継ぎ資料

## ビルド・書き込み手順

### PlatformIO を使う場合

`platformio.ini` は [pioarduino](https://zenn.dev/minenote/articles/3156c3406b04ac) **55.03.311**（`arduino-esp32` **3.3.11**）と **ESP32_Host_MIDI 7.3.1** に固定しています。`pio` は **Python 3.10–3.14** が必要です（3.15 ではビルドできません）。

1. このフォルダを VS Code（PlatformIO / pioarduino）で開くか、`pio run` でビルドします。
2. 外部5V電源を必ず外した状態で、AtomS3 Lite を PC に USB-C 接続します。
3. ビルド＆アップロードを実行します。

### Arduino IDE を使う場合

1. ボードマネージャで `esp32` by Espressif Systems **3.3.11**（3.0.0以上必須）をインストールします。
2. ライブラリマネージャで **[ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI)** **7.3.1** をインストールします。
3. `arduino/yamaha_p225_ble_midi/yamaha_p225_ble_midi.ino` を開き、以下のボード設定で書き込みます。
   - **Board**: `M5AtomS3`（または `ESP32S3 Dev Module`、Flash 8MB、PSRAM Disabled）
   - **USB Mode**: `USB-OTG (TinyUSB)`
   - **USB CDC On Boot**: `Disabled`
   - **Partition Scheme**: `8M with spiffs (3MB APP/1.5MB SPIFFS)` 等

### 2回目以降の再書き込み方法

`ARDUINO_USB_MODE=0`（USB-OTG）を有効化すると通常のシリアルポートが見えなくなります。再書き込み時は **PC に USB-C 接続した状態で側面リセットボタンを約2秒長押しし、内部の緑色 LED が点灯したら離す（消灯）** ことでダウンロードモードに入ります（[AtomS3-Lite 公式ドキュメント](https://docs.m5stack.com/ja/core/AtomS3-Lite)）。

## 内蔵 RGB LED（GPIO35）のステータス表示

| LEDの色・点滅 | 状態 |
| :--- | :--- |
| **青点滅** | BLE接続待ち（USB Host起動前・最大15秒待機／前面ボタン `GPIO41` で即スキップ可） |
| **黄点灯** | USB Host起動済み・P-225未接続 |
| **水色点灯** | P-225（USB）接続済み・BLE端末未接続 |
| **緑点灯** | P-225（USB）＋ BLE 両方接続完了（ブリッジ動作中） |
| **白フラッシュ** | MIDI送受信中（40ms） |

※赤と緑が逆に表示される場合は、`setLed()` 内の `rgbLedWrite(RGB_LED_PIN, r, g, b)` を `(RGB_LED_PIN, g, r, b)` に入れ替えてください。
