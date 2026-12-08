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

static void forwardEvent(const MIDIEventData& ev, MIDITransport& target) {
  uint8_t status = static_cast<uint8_t>(ev.statusCode | ev.channel0);

  // Program Change (0xC0) / Channel Pressure (0xD0) は2バイト、それ以外は3バイト
  if (ev.statusCode == 0xC0) {
    uint8_t msg[2] = { status, ev.noteNumber };
    target.sendMidiMessage(msg, 2);
  } else if (ev.statusCode == 0xD0) {
    // Channel Pressure の値はライブラリ上 velocity7 に入る
    uint8_t msg[2] = { status, ev.velocity7 };
    target.sendMidiMessage(msg, 2);
  } else if (ev.statusCode == 0xE0) {
    // Pitch Bend は14ビット値を LSB / MSB に分けて送る
    uint8_t msg[3] = { status,
                       static_cast<uint8_t>(ev.pitchBend14 & 0x7F),
                       static_cast<uint8_t>((ev.pitchBend14 >> 7) & 0x7F) };
    target.sendMidiMessage(msg, 3);
  } else {
    uint8_t msg[3] = { status, ev.noteNumber, ev.velocity7 };
    target.sendMidiMessage(msg, 3);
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
    // P-225のみ接続：水色点灯
    setLed(0, 20, 28);
  } else {
    // USB Host起動済み・P-225未接続：黄点灯
    setLed(28, 20, 0);
  }
}

void setup() {
  pinMode(BTN_PIN, INPUT_PULLUP);

  // 1. まずBLE-MIDIのみ起動してアドバタイズ開始
  ble.begin("Yamaha P-225 BLE");
  midiHandler.addTransport(&ble);
  midiHandler.begin();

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

  for (const auto& ev : midiHandler.getQueue()) {
    if (ev.index <= lastEventIndex) continue;
    lastEventIndex = ev.index;

    if (usbStarted && ev.source == &usb && ble.isConnected()) {
      forwardEvent(ev, ble);
      lastMidiMs = now;
    } else if (usbStarted && ev.source == &ble && usb.isConnected()) {
      forwardEvent(ev, usb);
      lastMidiMs = now;
    }
  }

  // 4. ステータスLED更新
  updateLed(now);
}
