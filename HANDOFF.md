# 引き継ぎ資料：Yamaha P-225 × M5Stack AtomS3 Lite BLE-MIDI 変換プロジェクト

作成日: 2026-12-04（2026-12-08 更新）

## 1. プロジェクトの目的と全体構成

[ヤマハ P-225](https://jp.yamaha.com/musical-instruments/pianos/products/p-series/p-225/) は内蔵 Bluetooth がオーディオ受信専用で **Bluetooth MIDI 非対応** ですが、背面の `USB TO HOST`（Type-B）端子は **クラスコンプライアント**（ドライバ不要の標準 USB Audio + USB MIDI）で動作します（[Yamaha P-225 Buying Guide](https://www.alexanderpeppe.com/digital-pianos/yamaha-p-225/)）。

手持ちの **[M5Stack AtomS3 Lite](https://docs.m5stack.com/ja/core/AtomS3-Lite)**（ESP32-S3FN8 搭載・ネイティブ USB OTG / BLE 5.0 対応）を USB ホストとして P-225 に直結し、スマホ・タブレット・PC から BLE-MIDI キーボード（`Yamaha P-225 BLE`）として使えるようにする自作プロジェクトです。

ファームウェア自体は P-225 専用ではなく、クラスコンプライアントな USB-MIDI 機器であれば接続できる汎用のブリッジです（中継はチャンネルメッセージのみ、SysEx・クロックは非対応、USB 機器 1 台・ハブ非対応、BLE 同時接続 1 台）。詳しくは [README.md](README.md) の「対応機器と制限事項」を参照してください。

- **データ経路**: `Yamaha P-225 (USB TO HOST)` ⇄ `USB-B to USB-C ケーブル` ⇄ `AtomS3 Lite (USB Host ⇄ BLE-MIDI)` ⇄ `スマホ / タブレット / PC`
- **電源経路**: P-225 側からは USB 給電されないため（Type-B デバイス端子の仕様、かつ P-225 に Type-A 端子なし）、AtomS3 Lite 側へ外部 5V 給電またはバッテリーベース装着が必要。

## 2. ハードウェア要件と電源設計

### 2.1 なぜ外部電源が必要か
- USB 規格上、5V（VBUS）を供給するのは常にホスト側（AtomS3 Lite）であり、`USB TO HOST`（Type-B）を持つ電子ピアノ側からは電源出力されません。
- AtomS3 Lite の 5V ラインは **USB-C（VBUS）・Grove（HY2.0-4P）・背面 5V ピンが基板内部で共通（双方向入出力）** のため（[Lang-ship の AtomS3 電源検証](https://lang-ship.com/blog/work/m5stack-atoms3-2/)）、Grove または背面 5V ピンから 5V を入れれば本体動作と USB VBUS 供給の両方をまかなえます。

### 2.2 おすすめの既製品アクセサリ比較

| 製品名 | 給電方式・特徴 | USB-C 干渉 | 向いている用途 |
| :--- | :--- | :--- | :--- |
| [ATOMIC バッテリーベース（M5STACK-A151）](https://www.switch-science.com/products/10375) | 背面ピンにスタック。200mAh 内蔵・5V/300mA 昇圧出力・ON/OFF 切替スイッチ付き（[公式ドキュメント](https://docs.m5stack.com/ja/atom/Atomic_Battery_Base)） | なし（USB-C 完全フリー） | 配線最小・持ち運び・PC再接続時の安全性重視 |
| [USB TypeC2Grove 外部電源供給ユニット（M5STACK-U151）](https://eleshop.jp/shop/g/gN26SMY/) | USB-C から最大 5V/3A を Grove へ供給。20cm HY2.0-4P ケーブル付属 | ケーブル接続で離せるため干渉しにくい | ピアノ横に常設して長時間使う場合 |
| [Groveコンバータ USB Type-C搭載（M5STACK-A162）](https://www.switch-science.com/products/10871) | 税込 671 円・過電流保護付き USB-C（最大 2A）。HY2.0-4P オス×2・メス×1 | **直挿しはUSB-Cと干渉するため不可**。別売 Grove ケーブルでメス端子接続が必要 | 安価に Grove 給電したい場合 |

※ [ATOM TailBAT（M5STACK-T001）](https://www.switch-science.com/products/6348) は Atom の USB-C 側を塞ぐ構造のため本プロジェクトには不向きです。

### 2.3 Grove（HY2.0-4P）ピンマップと安全上の注意

Grove 端子から自作ケーブル等で給電する場合の配線（[AtomS3-Lite 公式ドキュメント](https://docs.m5stack.com/ja/core/AtomS3-Lite)）：
- **黒**: `GND`
- **赤**: `5V`
- **黄**: `G2`（未接続・絶縁）
- **白**: `G1`（未接続・絶縁）

**安全上の必須ルール**:
1. **PC 再接続時は必ず外部 5V 電源を外す**（ATOMIC バッテリーベース使用時はスライドスイッチを OFF にする）。5V ラインに逆流防止ダイオードがないため、同時接続すると PC の USB ポートへ逆流する恐れがあります。
2. 背面ヘッダを使う場合、**`3V3` ピンには絶対に 5V を入力しない**こと。
3. 外部 5V 充電器・モバイルバッテリーは USB PD ではなく **5V 固定出力** のもの（500mA〜1A 以上）を使うこと。モバイルバッテリーは消費電流が小さいと自動オフすることがあるため、低電流モードの有無も確認すること。
4. ATOMIC バッテリーベースは **200mAh・5V/300mA 出力** のため、長時間の使用や USB バスパワー機器への給電には余裕がないことに注意。
5. ピアノ接続用の USB-C ケーブルは、Grove プラグと並んだ際に干渉しないよう **モールド部がスリムなもの** を推奨。

## 3. ファームウェア設計と既知の技術的リスク

### 3.1 使用ライブラリと実装内容
- ライブラリ: **[ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI) 7.3.1**（v7.2.0 以降で `arduino-esp32` 3.3.11 の USB 列挙バグ修正済み、[CHANGELOG](https://github.com/sauloverissimo/ESP32_Host_MIDI/blob/main/CHANGELOG.md)）
- ビルド基盤: `arduino-esp32 >= 3.0.0` 必須。PlatformIO では [pioarduino](https://zenn.dev/minenote/articles/3156c3406b04ac) **55.03.311**（`arduino-esp32` **3.3.11**）に固定。`pio` は **Python 3.10–3.14** が必要（3.15 は不可）。
- 実装機能（`src/main.cpp`）:
  - **BLE-first 遅延起動**: 起動直後は BLE-MIDI のみ開始し、BLE クライアント接続（＋500ms の GATT 初期化猶予）または前面ボタン（`GPIO41`）押下後に USB Host を起動（タイムアウトはなく、どちらも無ければ BLE 接続待ちのまま無期限に待機）。
  - **双方向ブリッジ**: `ev.source` 判定でエコーループを防ぎつつ、`USB ⇄ BLE` 双方向で 2 バイト／3 バイトのチャンネルメッセージを転送（SysEx・システムリアルタイムメッセージは転送しない）。
  - **内蔵 RGB LED（`GPIO35`）表示**: `rgbLedWrite()` を使用し、色変化時のみ更新して MIDI 遅延を防止。

### 3.2 実機検証で注意すべき 2 つのリスクと対策

1. **ESP32-S3 での USB Host + BLE 同時動作の不安定性**
   - [ESP32_Host_MIDI の README](https://github.com/sauloverissimo/ESP32_Host_MIDI) では、ESP32-S3 上での USB Host と無線（BLE/Wi-Fi）の同時利用に制限・不安定性がある旨が記載されています（同時利用の公式例は ESP32-P4 向け）。
   - また [esp32-midi-bridge のビルドドキュメント](https://github.com/guitarbeat/esp32-midi-bridge/blob/main/docs/build.md) でも、USB Host 先行起動時に macOS 等の BLE 接続が完了しない事象が報告されており、今回のコードではその回避策（BLE-first 起動）を組み込んでいます。
   - **フォールバック案**: 実機で `ESP32_Host_MIDI` の USB + BLE 同時動作がどうしても安定しない場合は、ESP32-S3 での同時動作実績がある **[esp32-midi-bridge](https://github.com/guitarbeat/esp32-midi-bridge)** を AtomS3 Lite（LCD なし・外部 VBUS 制御ピンなし）向けに移植するルートへ切り替えてください。

2. **Yamaha 複合デバイス（Audio + MIDI）の USB ディスクリプタ長**（**2026-12-08 に実機で発生・解決済み**）
   - ヤマハ製電子ピアノは USB Audio と USB MIDI のマルチインターフェース構成のため、ディスクリプタサイズ不足（`USB_HOST_CTRL_TRANSFER_MAX_SIZE`）で列挙に失敗する事例があります（[ESP32-S3 USB Host 検証スレッド](https://www.reddit.com/r/esp32/comments/1ffgkkl/esp32s3_usb_host_some_devices_not/?tl=ja)）。
   - **結果**: 既定の `CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE=256` では P-225 のコンフィグレーション記述子（USB Audio + MIDI 複合）が収まらず、`NEW_DEV` の前に列挙が失敗して一度も検出されなかった（LED 黄点灯のまま）。`platformio.ini` の `custom_sdkconfig = CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE=1024` で検出され（水色点灯、鍵盤で白フラッシュ）、解決した。
   - **Arduino IDE では直せない**: ESP-IDF がビルド済みライブラリのため設定を変更できない（esp32 3.3.11 では 256。新しいボードパッケージでは値が変わっている可能性あり）。Arduino IDE 版はビルドできても P-225（および同様の複合デバイス）を認識しない。小さな MIDI 専用機器なら動く可能性がある。
   - 認識しない場合は、`ESP32_Host_MIDI` のバージョン更新確認および、USB-C 端子が塞がった状態でのデバッグ手段（Wi-Fi UDP ログや Grove の `G1`/`G2` を使った外部 USB-UART シリアル出力）で列挙ログを確認してください。

### 3.3 ビルド・書き込みの落とし穴（2026-12-08 実機で確認）

- **初回ビルドが長い**: `custom_sdkconfig` により pioarduino が ESP-IDF のライブラリを作り直す。初回は約 5 分で、ESP-IDF 5.5.5 をダウンロードする。
- **`-DARDUINO_USB_MODE=0` を `build_flags` に書けない**: フレームワーク再ビルドで `"ARDUINO_USB_MODE" redefined [-Werror]` になる。このため `boards/atoms3-otg.json`（pioarduino の `m5stack-atoms3` のコピーで `-DARDUINO_USB_MODE=0`）を作り、`board = atoms3-otg` としている。
- **tool-scons の食い違い（Mac）**: pioarduino 55.03.311 の `platform.json` は tool-scons 4.8.1 を固定、PlatformIO Core 6.2 は ~4.11.1 を使うため、`custom_sdkconfig` のビルド中に互いを再インストールし、リンクが `ModuleNotFoundError: No module named 'SCons.Tool.FortranCommon'` で失敗する。回避策: `~/.platformio/platforms/espressif32/platform.json` の `packages."tool-scons"."package-version"` を `"4.41101.0"` にする。
- **古い BLE ボンディングが NVS に残る**: 以前 iPhone で使った Atom は、起動時に iPhone へ自動接続して Mac から見えなくなる。`pio run -t upload` は NVS を消さない。`pio pkg exec -p tool-esptoolpy -- esptool.py --port <ポート> erase-region 0x9000 0x5000`（`default_8MB.csv` の nvs。ダウンロードモードで実行）で消し、再書き込みする。

## 4. 次のアクション（実機テストチェックリスト）

- [ ] 電源構成を決定・調達する（`ATOMIC バッテリーベース` または `USB TypeC2Grove`）
- [ ] USB-B（オス）⇄ USB-C（オス）データケーブル（または USB-B ケーブル＋USB-C OTG 変換）を用意する
- [ ] `src/main.cpp` を AtomS3 Lite へビルド＆書き込みする
- [ ] 外部 5V 給電で起動し、LED が **青点滅** になることを確認する
- [ ] スマホ / PC の MIDI アプリ（Mac は「Audio MIDI 設定」>「ウインドウ」>「MIDI スタジオを表示」> Bluetooth アイコン）から `Yamaha P-225 BLE` へ接続し、LED が **黄点灯 →（P-225 接続で）緑点灯** になることを確認する
- [ ] 鍵盤の Note On/Off・ベロシティ・サステインペダル（CC64）操作時に **白フラッシュ** して端末側で発音・記録されることを確認する
- [ ] 長時間演奏時の切断・遅延・音切れがないか確認する
