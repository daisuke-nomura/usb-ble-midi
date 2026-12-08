# USB-MIDI to BLE-MIDI Bridge (M5Stack AtomS3 Lite)

[M5Stack AtomS3 Lite](https://docs.m5stack.com/ja/core/AtomS3-Lite)（ESP32-S3FN8）のネイティブ USB Host 機能で USB-MIDI 機器を受け、BLE-MIDI としてスマホ・タブレット・PC へ無線で中継する双方向ブリッジです。

ファームウェアは特定の機種に依存しておらず、**クラスコンプライアント（ドライバ不要）の USB-MIDI 機器** であれば接続できる想定です。動作確認は [ヤマハ P-225](https://jp.yamaha.com/musical-instruments/pianos/products/p-series/p-225/) の `USB TO HOST` 端子で行っています（P-225 は内蔵 Bluetooth がオーディオ専用で、Bluetooth MIDI に対応していません）。

![接続図: USB-MIDI 機器（P-225）と AtomS3 Lite を USB ケーブルでつなぎ、AtomS3 Lite から Mac / iPhone へ BLE-MIDI で無線接続する。電源は AtomS3 Lite の下に重ねた ATOMIC バッテリーベースから供給する](docs/images/connection.svg)

## 対応機器と制限事項

| 項目 | 内容 |
| :--- | :--- |
| 対応する USB 機器 | USB-MIDI クラスコンプライアント（MIDI Streaming）機器。電子ピアノ、MIDI キーボード、パッドコントローラーなど |
| 動作確認済み | ヤマハ P-225（`USB TO HOST`）。USB Audio + MIDI の複合デバイスで、コンフィグレーション記述子が 256 バイトを超えるため、PlatformIO 版（`CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE=1024`）でのみ認識します |
| ビルド環境による差 | **Arduino IDE 版（esp32 3.3.11 時点）では P-225 のような Audio + MIDI 複合デバイスを認識できません**（ビルド済み ESP-IDF の上限が 256 バイトで変更できないため。新しいボードパッケージでは上限が変わっている可能性があります）。小さな MIDI 専用機器は動く可能性があります。複合デバイスは PlatformIO でビルドしてください |
| 非対応の USB 機器 | 専用ドライバが必要な機器、USB-MIDI 以外の機器 |
| 接続台数 | USB 機器 1 台のみ。USB ハブ経由の接続には対応していません |
| 中継されるメッセージ | チャンネルメッセージのみ（ノートオン／オフ、コントロールチェンジ（サステインペダルなど）、プログラムチェンジなど）。双方向に中継します |
| 中継されないメッセージ | ポリフォニックキープレッシャー（0xA0）、システムエクスクルーシブ（SysEx）、MIDI クロック、スタート／ストップなどのシステムメッセージ |
| BLE の同時接続 | 1 台のみ（BLE セントラルは同時に 1 つまで） |
| BLE デバイス名 | `Yamaha P-225 BLE`（`src/main.cpp` の `ble.begin()` で変更できます） |

### バスパワー機器について

AtomS3 Lite は接続した USB 機器へ VBUS（5V）を供給しますが、その電源は AtomS3 Lite 側の給電元（バッテリーベースやモバイルバッテリー）に依存します。USB から電源を取るバスパワー機器は、給電元の電流が足りずに動作しないことがあります。P-225 のように自前の電源で動く（セルフパワー）機器が確実です。

## 必要なもの

- M5Stack AtomS3 Lite
- USB-MIDI 機器と AtomS3 Lite をつなぐケーブル（P-225 の場合は USB-B オス ⇄ USB-C オス、または USB-B ケーブル＋USB-C OTG 変換）
- AtomS3 Lite への給電手段（次節）

## 電源

AtomS3 Lite の USB-C 端子は USB 機器との接続に使うため、電源は別に用意します。USB 機器側（`USB TO HOST` 端子）からは電源が来ません。

- **[ATOMIC バッテリーベース（M5STACK-A151）](https://docs.m5stack.com/ja/atom/Atomic_Battery_Base)**: 背面ピンにスタックするだけで USB-C 端子を塞がず、配線も不要です。ただし容量は **200mAh**、出力は **5V/300mA** と小さいため、長時間の使用やバスパワー機器への給電には向きません。
- **モバイルバッテリー / USB 充電器**（Grove 端子や背面 5V ピン経由）: **USB PD ではなく 5V 固定出力** のものを使ってください。多くのモバイルバッテリーは消費電流が小さいと自動で電源が切れるため、低電流モード（常時出力モード）があるものを選ぶか、途中で切れることを前提にしてください。

### その他の給電アクセサリ

| 製品 | 特徴 | 注意 |
| :--- | :--- | :--- |
| [USB TypeC2Grove 外部電源供給ユニット（M5STACK-U151）](https://eleshop.jp/shop/g/gN26SMY/) | USB-C から最大 5V/3A を Grove へ供給。20cm ケーブル付属 | ピアノ横に常設して長時間使う場合向き |
| [Groveコンバータ USB Type-C搭載（M5STACK-A162）](https://www.switch-science.com/products/10871) | 過電流保護付き USB-C（最大 2A） | 直挿しは USB-C と干渉するため、別売 Grove ケーブルが必要 |

[ATOM TailBAT（M5STACK-T001）](https://www.switch-science.com/products/6348) は USB-C 側を塞ぐため使えません。

AtomS3 Lite の 5V ラインは USB-C（VBUS）・Grove・背面 5V ピンで共通なので、どこから 5V を入れても本体と USB 機器の両方に給電されます。Grove から自作ケーブルで給電する場合の配線は、**黒 = GND、赤 = 5V**、黄（G2）と白（G1）は未接続にします。背面ヘッダの **`3V3` ピンには 5V を入れないでください**。ピアノ用の USB-C ケーブルは、Grove プラグと干渉しないようモールド部の細いものを選んでください。

> [!WARNING]
> **PC（Mac など）との USB 接続と、バッテリー・外部 5V 給電を同時に行わないでください。** AtomS3 Lite の 5V ラインには逆流防止ダイオードがなく、PC の USB ポートへ電流が逆流する恐れがあります。書き込みのために PC へつなぐときは、必ずバッテリーベースのスイッチを OFF にするか外部電源を外してください。

## 使い方

### 接続手順

![起動と接続の順番: 1. USB-MIDI 機器の電源を入れる、2. USB ケーブルで AtomS3 Lite とつなぐ、3. バッテリーベースの電源を入れる（青点滅）、4. Mac / スマホから BLE で接続する、5. 緑点灯でブリッジ動作中](docs/images/startup.svg)

1. USB-MIDI 機器（P-225 など）の電源を入れます。
2. USB ケーブルで USB-MIDI 機器と AtomS3 Lite をつなぎます。
3. AtomS3 Lite の電源（バッテリー）を入れます。LED が **青点滅** になり、BLE 接続待ちの状態になります。
4. Mac / スマホなどから `Yamaha P-225 BLE` に接続します（下記）。
5. LED が **緑点灯** になればブリッジ動作中です。鍵盤などを操作すると LED が白くフラッシュします。

### BLE 接続待ちの動作

起動直後は BLE-MIDI のみを開始し、BLE 接続を待ってから USB Host を起動します（ESP32-S3 で USB Host を先に起動すると BLE 接続が完了しにくいため）。

- 時間制限はありません。BLE 端末が接続するまで、青点滅のまま待ち続けます。
- 前面ボタン（`GPIO41`）を押すと、待機を打ち切ってすぐに USB Host を起動します。

### Mac から接続する

BLE-MIDI 機器は macOS の「システム設定」>「Bluetooth」の一覧には表示されません。**Audio MIDI 設定** から接続します。

1. 「Audio MIDI 設定」アプリ（`/アプリケーション/ユーティリティ`）を開きます。
2. メニューの「ウインドウ」>「MIDI スタジオを表示」を選びます。
3. MIDI スタジオのツールバーにある **Bluetooth アイコン**（Bluetooth を構成）をクリックします。
4. 一覧に表示された `Yamaha P-225 BLE` の「接続」をクリックします。

接続後は、GarageBand や Logic Pro などの MIDI 入力として使えます。

### iPhone / iPad / Android から接続する

OS の Bluetooth 設定画面ではなく、BLE-MIDI に対応したアプリ側の Bluetooth MIDI 接続画面から接続してください。

### 別の端末に切り替える

BLE で同時に接続できるのは 1 台だけです。別の端末から使うときは、接続中の端末で切断してから接続し直してください。

## 内蔵 RGB LED（GPIO35）のステータス表示

![LED の色と状態の一覧](docs/images/led-states.svg)

| LED の色・点滅 | 状態 |
| :--- | :--- |
| **青点滅** | BLE 接続待ち（USB Host 起動前。接続するまで無期限に待機） |
| **黄点灯** | USB Host 起動済み・USB-MIDI 機器が未接続 |
| **水色点灯** | USB-MIDI 機器のみ接続済み・BLE 未接続 |
| **緑点灯** | USB-MIDI 機器と BLE の両方が接続済み（ブリッジ動作中） |
| **赤点灯** | USB Host の起動に失敗 |
| **紫点灯** | USB 機器を検出したが開けなかった（ディスクリプタ取得失敗など）。機器を外しても紫のまま残るので、電源を入れ直してください |
| **白フラッシュ** | MIDI 送受信中（40ms） |

※赤と緑が逆に表示される場合は、`setLed()` 内の `rgbLedWrite(RGB_LED_PIN, r, g, b)` を `(RGB_LED_PIN, g, r, b)` に入れ替えてください。

## 同梱ファイル

- `platformio.ini` — PlatformIO（pioarduino 55.03.311 / `arduino-esp32` 3.3.11、ESP32_Host_MIDI 7.3.1）用ビルド設定。ボードは `atoms3-otg`、`custom_sdkconfig` で USB 制御転送サイズを 1024 に拡大
- `boards/atoms3-otg.json` — pioarduino の `m5stack-atoms3` ボード定義のコピー。`-DARDUINO_USB_MODE=1` を `0`（OTG）に変えたもの
- `src/main.cpp` — PlatformIO 用ファームウェアソースコード
- `arduino/yamaha_p225_ble_midi/yamaha_p225_ble_midi.ino` — Arduino IDE 用スケッチ（`src/main.cpp` と同一内容）
- `docs/images/` — README で使っている図（SVG）

## ビルド・書き込み手順

> [!IMPORTANT]
> 書き込みの前に、バッテリーベースのスイッチを OFF にするか外部 5V 電源を外し、USB-MIDI 機器も外してください（上記の警告を参照）。

![書き込みのときの接続: Mac と AtomS3 Lite を USB-C でつなぎ、バッテリーは OFF、USB-MIDI 機器は外しておく](docs/images/flashing.svg)

### PlatformIO を使う場合

`platformio.ini` は [pioarduino](https://zenn.dev/minenote/articles/3156c3406b04ac) **55.03.311**（`arduino-esp32` **3.3.11**）と **ESP32_Host_MIDI 7.3.1** に固定しています。`pio` は **Python 3.10–3.14** が必要です（3.15 ではビルドできません）。

1. このフォルダを VS Code（PlatformIO / pioarduino）で開くか、`pio run` でビルドします。
2. AtomS3 Lite を PC に USB-C 接続します。
3. ビルド＆アップロードを実行します（`pio run -t upload`）。

`custom_sdkconfig = CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE=1024` を指定しているため、pioarduino が ESP-IDF のライブラリを作り直します。**初回ビルドは約 5 分かかり、ESP-IDF 5.5.5 をダウンロードします**。この設定が既定の 256 では、P-225 のように記述子が長い機器は列挙に失敗して認識されません（LED が黄点灯のまま）。

`platformio.ini` の `board = atoms3-otg` は `boards/atoms3-otg.json` を指します。`build_flags` に `-DARDUINO_USB_MODE=0` を足すと、フレームワーク再ビルドで `"ARDUINO_USB_MODE" redefined [-Werror]` となって失敗するため、専用ボード定義にしています。

> [!NOTE]
> **Mac でビルドが `ModuleNotFoundError: No module named 'SCons.Tool.FortranCommon'` で失敗する場合**: pioarduino 55.03.311 の `platform.json` は tool-scons 4.8.1 を指定していますが、PlatformIO Core 6.2 は ~4.11.1 を使うため、`custom_sdkconfig` のビルド中に互いを再インストールしてしまいます。`~/.platformio/platforms/espressif32/platform.json` の `packages."tool-scons"."package-version"` を `"4.41101.0"` にして回避してください。

### Arduino IDE を使う場合

> [!WARNING]
> Arduino IDE のボードパッケージは ESP-IDF がビルド済みで、`CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE` を変更できません（esp32 3.3.11 では 256）。そのためビルドと書き込みはできても、**P-225（Audio + MIDI 複合デバイス）は認識されません**（LED が黄点灯のまま）。同様の複合デバイスも非対応と考えてください。記述子の短い MIDI 専用機器だけが対象です。P-225 には PlatformIO を使ってください。

1. ボードマネージャで `esp32` by Espressif Systems **3.3.11**（3.0.0 以上必須）をインストールします。
2. ライブラリマネージャで **[ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI)** **7.3.1** をインストールします。
3. `arduino/yamaha_p225_ble_midi/yamaha_p225_ble_midi.ino` を開き、以下のボード設定で書き込みます。
   - **Board**: `M5AtomS3`（または `ESP32S3 Dev Module`、Flash 8MB、PSRAM Disabled）
   - **USB Mode**: `USB-OTG (TinyUSB)`
   - **USB CDC On Boot**: `Disabled`
   - **Partition Scheme**: `8M with spiffs (3MB APP/1.5MB SPIFFS)` 等

### 2 回目以降の再書き込み（ダウンロードモード）

このファームウェアは USB を Host（OTG）モードで使うため、書き込み後は PC からシリアルポートが見えなくなります。再書き込みするときは、**PC に USB-C 接続した状態で側面のリセットボタンを約 2 秒長押し** し、内部の緑色 LED が点灯したら離してダウンロードモードに入ってから書き込みます（[AtomS3-Lite 公式ドキュメント](https://docs.m5stack.com/ja/core/AtomS3-Lite)）。

## トラブルシューティング

- **Mac の Bluetooth 設定に出てこない**: 正常です。「Audio MIDI 設定」の MIDI スタジオから接続してください。
- **一覧に `Yamaha P-225 BLE` が出てこない**: 他の端末が接続中でないか確認してください（同時接続は 1 台まで）。接続中の端末が切断すると、自動で再びアドバタイズを始めます。
- **黄点灯のまま変わらない**: USB-MIDI 機器が認識されていません。機器の電源、ケーブル（充電専用ケーブルでないか）、機器がクラスコンプライアントか、ハブを挟んでいないかを確認してください。バスパワー機器の場合は電源不足の可能性があります。P-225 など Audio + MIDI 複合デバイスで続く場合は、Arduino IDE 版ではないか（PlatformIO 版で `custom_sdkconfig` が効いているか）を確認してください。
- **Mac から `Yamaha P-225 BLE` が見えない（以前 iPhone などで使っていた）**: 古い BLE ボンディング情報が Atom の NVS に残り、起動時に iPhone へ自動接続して Mac から隠れていることがあります。`pio run -t upload` は NVS を消さないため、`pio pkg exec -p tool-esptoolpy -- esptool.py --port <ポート> erase-region 0x9000 0x5000`（`default_8MB.csv` の nvs パーティション）で消してから書き込み直してください（ダウンロードモードで実行）。
- **途中で電源が切れる**: モバイルバッテリーの自動オフ、またはバッテリーベースの容量切れが考えられます。
- **SysEx を使う機能（音色エディターなど）が動かない**: SysEx は中継しない仕様です。

## 動作確認の状況

2026-12-08 に、P-225（ATOMIC バッテリーベース給電）→ AtomS3 Lite → MacBook Air（Audio MIDI 設定で Bluetooth 接続）で、鍵盤の Note On/Off が Mac のアプリに届くことを確認しました。Mac から P-225 へ送る方向（和音を含む）も、修正後（`dd0409e`）に期待どおり動くことを確認しました。

まだ確認していないこと:

- ベロシティとサステインペダル（CC64）が正しく届くか
- 長時間演奏したときに切断・遅延・音切れがないか

USB Host と BLE の同時動作が不安定な場合の代替案として、ESP32-S3 での実績がある [esp32-midi-bridge](https://github.com/guitarbeat/esp32-midi-bridge) を AtomS3 Lite 向けに移植する方法があります。
