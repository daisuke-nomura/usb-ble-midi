# usb-ble-midi

USB-MIDI to BLE-MIDI Bridge (M5Stack AtomS3 Lite)

日本語 | [English](README.en.md)

USB-MIDI 機器（電子ピアノや MIDI キーボード）を、ケーブルなしで Mac や iPhone から使えるようにするファームウェアです。[M5Stack AtomS3 Lite](https://docs.m5stack.com/ja/core/AtomS3-Lite)（ESP32-S3）を USB ホストとして機器につなぎ、受け取った MIDI を Bluetooth（BLE-MIDI）で送ります。Mac / iPhone からの MIDI も機器へ送り返す、双方向の中継です。

動作確認は [ヤマハ P-225](https://jp.yamaha.com/musical-instruments/pianos/products/p-series/p-225/) で行っています。P-225 は内蔵 Bluetooth がオーディオ専用で、Bluetooth MIDI に対応していないため、このブリッジを作りました。ドライバ不要（クラスコンプライアント）の USB-MIDI 機器であれば、P-225 以外でも使える想定です。

![接続図: USB-MIDI 機器（P-225）と AtomS3 Lite を USB ケーブルでつなぎ、AtomS3 Lite から Mac / iPhone へ BLE-MIDI で無線接続する。電源は AtomS3 Lite の下に重ねた ATOMIC バッテリーベースから供給する](docs/images/connection.svg)

## 目次

- [必要なもの](#必要なもの)
- [使い方](#使い方)
- [LED の表示](#led-の表示)
- [対応機器と制限事項](#対応機器と制限事項)
- [電源について](#電源について)
- [ファームウェアの書き込み](#ファームウェアの書き込み)
- [トラブルシューティング](#トラブルシューティング)
- [動作確認の状況](#動作確認の状況)
- [仕組みとファイル構成](#仕組みとファイル構成)

## 必要なもの

| もの | 補足 |
| :--- | :--- |
| M5Stack AtomS3 Lite | |
| [ATOMIC バッテリーベース（M5STACK-A151）](https://docs.m5stack.com/ja/atom/Atomic_Battery_Base) | AtomS3 Lite の電源。USB 機器側からは電源が来ないため必要です。ほかの給電方法は[電源について](#電源について)を参照 |
| USB ケーブル | 機器と AtomS3 Lite をつなぐ、**データ通信対応** のもの。P-225 なら USB-B オス ⇄ USB-C オス（または USB-B ケーブル＋USB-C OTG 変換） |
| Mac（書き込み用） | PlatformIO でビルド・書き込みします。[ファームウェアの書き込み](#ファームウェアの書き込み)を参照 |

## 使い方

ファームウェアを書き込んだ AtomS3 Lite を用意してから、次の順番でつなぎます。

![起動と接続の順番: 1. USB-MIDI 機器の電源を入れる、2. USB ケーブルで AtomS3 Lite とつなぐ、3. バッテリーベースの電源を入れる（青点滅）、4. Mac / スマホから BLE で接続する、5. 緑点灯でブリッジ動作中](docs/images/startup.svg)

1. USB-MIDI 機器（P-225 など）の電源を入れます。
2. USB ケーブルで USB-MIDI 機器と AtomS3 Lite をつなぎます。
3. バッテリーベースの電源を入れます。LED が **青点滅** になり、BLE の接続待ちになります。青点滅は接続されるまで続きます。
4. Mac / iPhone などから `USB-BLE MIDI` に接続します（下記）。
5. LED が **緑点灯** になれば使えます。鍵盤を弾くと LED が一瞬白く光ります。

### Mac から接続する

BLE-MIDI 機器は「システム設定」>「Bluetooth」の一覧には出てきません。**Audio MIDI 設定** から接続します。

1. 「Audio MIDI 設定」アプリ（`/アプリケーション/ユーティリティ`）を開きます。
2. メニューの「ウインドウ」>「MIDI スタジオを表示」を選びます。
3. MIDI スタジオのツールバーにある **Bluetooth アイコン**（Bluetooth を構成）をクリックします。
4. 一覧に表示された `USB-BLE MIDI` の「接続」をクリックします。

接続すると、GarageBand や Logic Pro、ブラウザの Web MIDI など、Mac 上の MIDI 対応アプリから使えます。

### iPhone / iPad / Android から接続する

OS の Bluetooth 設定画面ではなく、BLE-MIDI に対応したアプリの Bluetooth MIDI 接続画面から接続してください。

### 別の端末に切り替える

BLE で同時に接続できるのは 1 台だけです。別の端末で使うときは、今つながっている端末で切断してから接続し直してください。

## LED の表示

![LED の色と状態の一覧](docs/images/led-states.svg)

| LED | 状態 | どうするか |
| :--- | :--- | :--- |
| **青点滅** | BLE の接続待ち | Mac / iPhone から接続する |
| **黄点灯** | USB-MIDI 機器を認識していない | 機器の電源とケーブルを確認する（[トラブルシューティング](#トラブルシューティング)） |
| **水色点灯** | USB-MIDI 機器だけ接続中（BLE 未接続） | Mac / iPhone から接続し直す |
| **緑点灯** | USB と BLE の両方が接続済み | そのまま使える |
| **白フラッシュ** | MIDI を送受信した瞬間（40ms） | |
| **赤点灯** | USB ホストの起動に失敗 | 電源を入れ直す |
| **紫点灯** | USB 機器を検出したが開けなかった（記述子の取得失敗など） | 機器を外しても紫のまま残るので、電源を入れ直す |

## 対応機器と制限事項

| 項目 | 内容 |
| :--- | :--- |
| 対応する USB 機器 | ドライバ不要（クラスコンプライアント）の USB-MIDI 機器。電子ピアノ、MIDI キーボード、パッドコントローラーなど |
| 動作確認済み | ヤマハ P-225（背面の `USB TO HOST` 端子） |
| 使えない USB 機器 | 専用ドライバが必要な機器、USB-MIDI 以外の機器 |
| 接続台数 | USB 機器 1 台、BLE 端末 1 台まで。USB ハブ経由の接続には対応していません |
| 中継するメッセージ | チャンネルメッセージ（ノートオン／オフ、コントロールチェンジ（サステインペダルなど）、プログラムチェンジ、チャンネルプレッシャー、ピッチベンド）。双方向 |
| 中継しないメッセージ | ポリフォニックキープレッシャー、システムエクスクルーシブ（SysEx）、MIDI クロック、スタート／ストップなどのシステムメッセージ |
| BLE デバイス名 | どの機器をつないでも `USB-BLE MIDI`。変えたい場合は `src/main.cpp` の `ble.begin()` を書き換えます |

**USB から電源を取る機器（バスパワー機器）について**: AtomS3 Lite は USB 端子から機器へ 5V を出しますが、その電源はバッテリーベースから来ています。バッテリーベースの出力は 5V/300mA と小さいため、バスパワー機器は電流が足りずに動かないことがあります。P-225 のように自前の電源で動く機器が確実です。

**Audio + MIDI の複合機器について**: P-225 のように USB オーディオと MIDI を兼ねる機器は、USB の記述子が長いため、PlatformIO でビルドしたファームウェアでないと認識されません（[ファームウェアの書き込み](#ファームウェアの書き込み)を参照）。

## 電源について

AtomS3 Lite の USB-C 端子は機器との接続に使うため、電源は別に用意します。AtomS3 Lite の 5V ラインは USB-C・Grove 端子・背面 5V ピンで共通なので、どこから 5V を入れても、本体と USB 機器の両方に給電されます。

> [!WARNING]
> **Mac などの PC と USB でつないでいるときは、バッテリーや外部 5V を同時につながないでください。** AtomS3 Lite の 5V ラインには逆流防止ダイオードがなく、PC の USB ポートへ電流が逆流する恐れがあります。書き込みのときは、必ずバッテリーベースのスイッチを OFF にしてください。

| 給電方法 | 特徴 | 注意 |
| :--- | :--- | :--- |
| [ATOMIC バッテリーベース（M5STACK-A151）](https://docs.m5stack.com/ja/atom/Atomic_Battery_Base) | 背面ピンに重ねるだけ。USB-C 端子を塞がず、配線も不要 | 容量 200mAh、出力 5V/300mA と小さい。長時間の演奏やバスパワー機器には向かない |
| モバイルバッテリー / USB 充電器（Grove または背面 5V ピン経由） | 長時間使える | **USB PD ではなく 5V 固定出力** のものを使う。消費電流が小さいと自動で電源が切れるモバイルバッテリーが多いので、低電流モード（常時出力）があるものを選ぶ |
| [USB TypeC2Grove 外部電源供給ユニット（M5STACK-U151）](https://eleshop.jp/shop/g/gN26SMY/) | USB-C から最大 5V/3A を Grove へ供給。20cm ケーブル付属 | ピアノの横に常設する場合向き |
| [Groveコンバータ USB Type-C搭載（M5STACK-A162）](https://www.switch-science.com/products/10871) | 過電流保護付き USB-C（最大 2A） | 直挿しは USB-C と干渉するため、別売の Grove ケーブルが必要 |

- [ATOM TailBAT（M5STACK-T001）](https://www.switch-science.com/products/6348) は USB-C 端子を塞ぐため使えません。
- Grove 端子に自作ケーブルで給電する場合は、**黒 = GND、赤 = 5V** をつなぎ、黄（G2）と白（G1）は何もつなぎません。
- 背面ヘッダの **`3V3` ピンには 5V を入れないでください**。
- 機器用の USB-C ケーブルは、Grove プラグと干渉しないよう、端子の根元（モールド部）が細いものを選んでください。

## ファームウェアの書き込み

PlatformIO（Mac）でビルドして書き込みます。

![書き込みのときの接続: Mac と AtomS3 Lite を USB-C でつなぎ、バッテリーは OFF、USB-MIDI 機器は外しておく](docs/images/flashing.svg)

> [!IMPORTANT]
> 書き込む前に、バッテリーベースのスイッチを OFF にし、USB-MIDI 機器を外してください。

### PlatformIO でビルド・書き込みする

`platformio.ini` で [pioarduino](https://github.com/pioarduino/platform-espressif32) **55.03.311**（`arduino-esp32` **3.3.11**）と [ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI) **7.3.1** に固定しています。`pio` には **Python 3.10〜3.14** が必要です（3.15 ではビルドできません）。

1. このフォルダを VS Code（PlatformIO / pioarduino 拡張）で開くか、ターミナルで `pio run` を実行してビルドします。
2. AtomS3 Lite を Mac に USB-C でつなぎます。
3. `pio run -t upload` で書き込みます。

**初回ビルドは約 5 分かかります。** P-225 のような複合機器を認識させるため、`custom_sdkconfig` で USB の制御転送サイズを 1024 に広げており（既定は 256）、そのために pioarduino が ESP-IDF 5.5.5 をダウンロードしてフレームワークを作り直すからです。

> [!NOTE]
> **ビルドが `ModuleNotFoundError: No module named 'SCons.Tool.FortranCommon'` で失敗する場合**: pioarduino 55.03.311 の `platform.json` が指定する tool-scons 4.8.1 と、PlatformIO Core 6.2 が使う ~4.11.1 が、ビルド中に互いを入れ替えてしまうのが原因です。`~/.platformio/platforms/espressif32/platform.json` の `packages."tool-scons"."package-version"` を `"4.41101.0"` に書き換えてください。

### 2 回目以降の書き込み（ダウンロードモード）

このファームウェアは USB をホストとして使うため、一度書き込むと Mac からシリアルポートが見えなくなります。2 回目以降は、**Mac に USB-C でつないだ状態で側面のリセットボタンを約 2 秒長押し** し、内部の緑色 LED が点灯したら離してダウンロードモードにしてから書き込みます（[AtomS3-Lite 公式ドキュメント](https://docs.m5stack.com/ja/core/AtomS3-Lite)）。

### Arduino IDE を使う場合（P-225 では使えません）

Arduino IDE のボードパッケージは ESP-IDF がビルド済みで、USB の制御転送サイズを変えられません（esp32 3.3.11 では 256）。そのため、書き込みはできても **P-225 などの Audio + MIDI 複合機器は認識されません**（LED が黄点灯のまま）。記述子の短い MIDI 専用機器なら動く可能性があります。新しいボードパッケージでは上限が変わっている可能性もあります。

1. ボードマネージャで `esp32` by Espressif Systems **3.3.11**（3.0.0 以上必須）をインストールします。
2. ライブラリマネージャで **ESP32_Host_MIDI 7.3.1** をインストールします。
3. `arduino/usb_ble_midi/usb_ble_midi.ino` を開き、次のボード設定で書き込みます。
   - **Board**: `M5AtomS3`（または `ESP32S3 Dev Module`、Flash 8MB、PSRAM Disabled）
   - **USB Mode**: `USB-OTG (TinyUSB)`
   - **USB CDC On Boot**: `Disabled`
   - **Partition Scheme**: `8M with spiffs (3MB APP/1.5MB SPIFFS)` など

## トラブルシューティング

| 症状 | 原因と対処 |
| :--- | :--- |
| Mac の Bluetooth 設定に出てこない | 正常です。「Audio MIDI 設定」の MIDI スタジオから接続してください |
| Audio MIDI 設定の一覧に `USB-BLE MIDI` が出てこない | 別の端末が接続中かもしれません（同時接続は 1 台まで）。その端末で切断すると、自動で再び見えるようになります |
| 以前のファームウェアで使っていて、古い名前が残っている | 2026-12-20 より前のファームウェアは `Yamaha P-225 BLE` という名前でした。Audio MIDI 設定の Bluetooth の一覧に古い名前が残っていたら、それを削除してから `USB-BLE MIDI` に接続し直してください |
| 以前 iPhone で使っていて、Mac から見えない | AtomS3 Lite に古いペアリング情報が残り、起動時に iPhone へ自動でつながっていることがあります。下の「ペアリング情報を消す」を参照してください |
| 黄点灯のまま変わらない | USB-MIDI 機器を認識していません。機器の電源、ケーブル（充電専用ケーブルでないか）、ハブを挟んでいないか、機器がドライバ不要かを確認してください。バスパワー機器なら電源不足の可能性があります。P-225 などの複合機器なら、PlatformIO でビルドしたファームウェアか確認してください |
| 紫点灯になる | 機器を検出したものの開けませんでした。電源を入れ直してください。続く場合は、PlatformIO 版か確認してください |
| 途中で電源が切れる | モバイルバッテリーの自動オフ、またはバッテリーベースの容量切れが考えられます |
| 音色エディターなど SysEx を使う機能が動かない | SysEx は中継しない仕様です |
| LED の赤と緑が入れ替わって見える | `setLed()` 内の `rgbLedWrite(RGB_LED_PIN, r, g, b)` を `(RGB_LED_PIN, g, r, b)` に変えてください |

**ペアリング情報を消す**: `pio run -t upload` では消えないため、ダウンロードモードにしてから次を実行し、書き込み直してください（`<ポート>` は Mac 上のシリアルポート）。

```sh
pio pkg exec -p tool-esptoolpy -- esptool.py --port <ポート> erase-region 0x9000 0x5000
```

`0x9000`〜`0xDFFF` は `default_8MB.csv` の NVS 領域です。

## 動作確認の状況

2026-12-08 に、P-225（ATOMIC バッテリーベース給電）→ AtomS3 Lite → MacBook Air（Audio MIDI 設定で接続）の構成で、次を確認しました。

- 鍵盤のノートオン／オフが Mac のアプリに届く
- Mac から P-225 へ送った音（和音を含む）が鳴る

まだ確認していないこと:

- ベロシティとサステインペダル（CC64）が正しく届くか
- 長時間演奏したときに切断・遅延・音切れがないか

USB ホストと BLE の同時動作が不安定な場合の代替案として、ESP32-S3 での実績がある [esp32-midi-bridge](https://github.com/guitarbeat/esp32-midi-bridge) を AtomS3 Lite 向けに移植する方法があります。

## 仕組みとファイル構成

### 起動の流れ

ESP32-S3 では、USB ホストを先に起動すると BLE 接続が完了しにくいことが知られています。そのため、起動直後は BLE だけを始め、BLE 端末が接続してから 0.5 秒後に USB ホストを起動します。BLE 接続までは時間制限なしで待ちます。BLE 接続より先に USB ホストを起動したいときは、前面ボタン（`GPIO41`）を押します。

Mac / iPhone から機器への送信は、前の USB 転送が終わるまで次を送れないため、最大 64 件までためて順番に送ります（和音などで取りこぼさないため）。USB 機器が外れると、たまっていた分は捨てます。

### ファイル構成

| ファイル | 内容 |
| :--- | :--- |
| `platformio.ini` | PlatformIO のビルド設定（pioarduino 55.03.311 / ESP32_Host_MIDI 7.3.1、`custom_sdkconfig` で USB 制御転送サイズを 1024 に変更） |
| `boards/atoms3-otg.json` | pioarduino の `m5stack-atoms3` ボード定義を、USB を OTG モード（`ARDUINO_USB_MODE=0`）にして複製したもの。`build_flags` で指定すると、フレームワークの作り直し時に再定義エラーになるため |
| `src/main.cpp` | ファームウェア本体 |
| `arduino/usb_ble_midi/usb_ble_midi.ino` | Arduino IDE 用スケッチ（`src/main.cpp` と同じ内容） |
| `docs/images/` | README の図（SVG）。`*.en.svg` は英語版 README 用 |

## 商標について

Yamaha（ヤマハ）および P-225 は、ヤマハ株式会社の商標または登録商標です。このプロジェクトはヤマハ株式会社とは関係がありません。P-225 は動作確認に使った機器として記載しています。

## ライセンス

[MIT License](LICENSE) です。無保証で提供します。

`boards/atoms3-otg.json` は、[pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32)（Apache License 2.0）の `boards/m5stack-atoms3.json` をもとに、`ARDUINO_USB_MODE` を `1` から `0` に変えたものです。

ビルド時に取得する [ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI)（MIT）、[arduino-esp32](https://github.com/espressif/arduino-esp32)（LGPL-2.1）、[ESP-IDF](https://github.com/espressif/esp-idf)（Apache License 2.0）は、それぞれのライセンスに従います。このリポジトリには含まれていません。
