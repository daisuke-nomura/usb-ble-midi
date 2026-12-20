#include <Arduino.h>
#include <ESP32_Host_MIDI.h>
#include <USBConnection.h>
#include <BLEConnection.h>

// AtomS3 Lite ハードウェアピン定義
constexpr uint8_t RGB_LED_PIN = 35;  // 内蔵RGB LED (WS2812B-2020)
constexpr uint8_t BTN_PIN     = 41;  // 前面ボタン (押下時 LOW)

// タイミング設定
constexpr uint32_t BLE_SETTLE_DELAY_MS = 500;   // BLE接続後、GATT購読完了を待つ猶予 (0.5秒)
constexpr uint32_t MIDI_FLASH_MS       = 40;    // MIDI送受信時の白フラッシュ時間 (40ms)

// MIDI設定
constexpr int    HANDLER_MAX_EVENTS = 64;  // ハンドラのイベントキュー長 (既定20、上限100)
constexpr size_t PENDING_Q_SIZE     = 64;  // BLE→USB 送信待ちFIFOの件数

USBConnection usb;
BLEConnection ble;

static int64_t  lastEventIndex = 0;
static bool     usbStarted     = false;
static bool     usbBeginOk     = false;
static uint32_t bleConnectedMs = 0;
static uint32_t lastMidiMs     = 0;

// 色が変化したときだけLEDを更新（MIDI処理の遅延防止）
static void setLed(uint8_t r, uint8_t g, uint8_t b) {
  static uint8_t prevR = 255, prevG = 255, prevB = 255;
  if (r == prevR && g == prevG && b == prevB) return;
  prevR = r;
  prevG = g;
  prevB = b;
  rgbLedWrite(RGB_LED_PIN, r, g, b);
}

static void startUsbHost() {
  if (usbStarted) return;
  usbBeginOk = usb.begin();
  midiHandler.addTransport(&usb);
  usbStarted = true;
}

// MIDIイベントを送信用バイト列に変換する。戻り値はバイト数
static size_t encodeEvent(const MIDIEventData& ev, uint8_t msg[3]) {
  msg[0] = static_cast<uint8_t>(ev.statusCode | ev.channel0);

  // Program Change (0xC0) / Channel Pressure (0xD0) は2バイト、それ以外は3バイト
  if (ev.statusCode == 0xC0) {
    msg[1] = ev.noteNumber;
    return 2;
  } else if (ev.statusCode == 0xD0) {
    // Channel Pressure の値はライブラリ上 velocity7 に入る
    msg[1] = ev.velocity7;
    return 2;
  } else if (ev.statusCode == 0xE0) {
    // Pitch Bend は14ビット値を LSB / MSB に分けて送る
    msg[1] = static_cast<uint8_t>(ev.pitchBend14 & 0x7F);
    msg[2] = static_cast<uint8_t>((ev.pitchBend14 >> 7) & 0x7F);
    return 3;
  }
  msg[1] = ev.noteNumber;
  msg[2] = ev.velocity7;
  return 3;
}

// 送信結果 (成功したか) を返す
static bool forwardEvent(const MIDIEventData& ev, MIDITransport& target) {
  uint8_t msg[3];
  const size_t len = encodeEvent(ev, msg);
  return target.sendMidiMessage(msg, len);
}

// BLE→USB 用の固定長FIFO (ヒープ不使用)。
// USBの送信は前の転送が終わるまで失敗するため、和音などで取りこぼさないよう一旦ためて順番に送る
struct PendingMsg {
  uint8_t data[3];
  uint8_t len;
};
static PendingMsg pendingQ[PENDING_Q_SIZE];
static size_t     pendingHead  = 0;  // 次に送る位置
static size_t     pendingCount = 0;

// FIFOに追加する。満杯のときは新しいメッセージを捨てる
// (古いものを捨てると NoteOn だけ消えて NoteOff が残るなど、順序が崩れやすいため)
static void pendingPush(const uint8_t* data, size_t len) {
  if (pendingCount >= PENDING_Q_SIZE) return;
  PendingMsg& m = pendingQ[(pendingHead + pendingCount) % PENDING_Q_SIZE];
  memcpy(m.data, data, len);
  m.len = static_cast<uint8_t>(len);
  pendingCount++;
}

// 先頭から順に送り、送信に失敗したら次のloopで再試行する
static void pendingFlush(uint32_t now) {
  while (pendingCount > 0) {
    const PendingMsg& m = pendingQ[pendingHead];
    if (!usb.sendMidiMessage(m.data, m.len)) break;
    pendingHead = (pendingHead + 1) % PENDING_Q_SIZE;
    pendingCount--;
    lastMidiMs = now;
  }
}

static void updateLed(uint32_t now) {
  // MIDI送受信直後は一瞬だけ白フラッシュ
  if (lastMidiMs != 0 && (now - lastMidiMs) < MIDI_FLASH_MS) {
    setLed(32, 32, 32);
    return;
  }

  const bool bleOk = ble.isConnected();
  const bool usbOk = usbStarted && usb.isConnected();

  if (!usbStarted) {
    // BLE待機中：青点滅（500ms周期）
    bool on = ((now / 500) % 2) == 0;
    setLed(0, 0, on ? 30 : 0);
  } else if (!usbBeginOk) {
    // USB Hostの起動に失敗：赤点灯
    setLed(28, 0, 0);
  } else if (!usbOk && usb.getLastError().length() > 0) {
    // USB機器は検出したが開けなかった（ディスクリプタ取得失敗など）：紫点灯
    setLed(28, 0, 28);
  } else if (usbOk && bleOk) {
    // 両方接続完了：緑点灯
    setLed(0, 28, 0);
  } else if (usbOk) {
    // USB-MIDI機器のみ接続：水色点灯
    setLed(0, 20, 28);
  } else {
    // USB Host起動済み・USB-MIDI機器未接続：黄点灯
    setLed(28, 20, 0);
  }
}

void setup() {
  pinMode(BTN_PIN, INPUT_PULLUP);

  // 1. まずBLE-MIDIのみ起動してアドバタイズ開始
  ble.begin("Atom USB-BLE MIDI");
  midiHandler.addTransport(&ble);
  MIDIHandlerConfig config;  // 他の設定は既定値のまま
  config.maxEvents = HANDLER_MAX_EVENTS;
  midiHandler.begin(config);

  setLed(0, 0, 30);
}

void loop() {
  const uint32_t now = millis();

  // 2. USB Hostの遅延起動判定
  if (!usbStarted) {
    if (ble.isConnected()) {
      if (bleConnectedMs == 0) {
        bleConnectedMs = now;
      } else if (now - bleConnectedMs >= BLE_SETTLE_DELAY_MS) {
        // BLE接続＋GATT初期化の猶予後にUSB Hostを起動
        startUsbHost();
      }
    } else {
      bleConnectedMs = 0;
      // 前面ボタン押下で即起動 (BLE接続まで無期限に待機)
      if (digitalRead(BTN_PIN) == LOW) {
        startUsbHost();
      }
    }
  }

  // 3. MIDIイベントのポーリングと双方向ブリッジ
  midiHandler.task();

  // USBが切れたら送信待ちを捨てる (再接続後に古い音が鳴らないように)
  if (!usbStarted || !usb.isConnected()) pendingCount = 0;

  for (const auto& ev : midiHandler.getQueue()) {
    if (ev.index <= lastEventIndex) continue;
    lastEventIndex = ev.index;

    if (usbStarted && ev.source == &usb && ble.isConnected()) {
      // BLE送信は連続して呼んでも詰まらないのでキューは使わない。成功時のみフラッシュ
      if (forwardEvent(ev, ble)) lastMidiMs = now;
    } else if (usbStarted && ev.source == &ble && usb.isConnected()) {
      uint8_t msg[3];
      const size_t len = encodeEvent(ev, msg);
      pendingPush(msg, len);
    }
  }

  // BLE→USB の送信待ちを先頭から送る (順序維持)
  if (usbStarted && usb.isConnected()) pendingFlush(now);

  // 4. ステータスLED更新
  updateLed(now);
}
