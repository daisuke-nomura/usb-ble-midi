# usb-ble-midi

USB-MIDI to BLE-MIDI Bridge (M5Stack AtomS3 Lite)

[日本語](README.md) | English

Firmware that lets you use a USB-MIDI device (a digital piano or MIDI keyboard) from a Mac or iPhone without a cable. An [M5Stack AtomS3 Lite](https://docs.m5stack.com/en/core/AtomS3-Lite) (ESP32-S3) acts as a USB host for the device and sends the MIDI it receives over Bluetooth (BLE-MIDI). MIDI from the Mac / iPhone is sent back to the device too, so the bridge works in both directions.

It has been tested with the [Yamaha P-225](https://jp.yamaha.com/musical-instruments/pianos/products/p-series/p-225/). The P-225's built-in Bluetooth is audio only and does not support Bluetooth MIDI, which is why this bridge was made. Any class-compliant (driverless) USB-MIDI device should work, not just the P-225.

![Connection diagram: the USB-MIDI device (P-225) and the AtomS3 Lite are connected with a USB cable, and the AtomS3 Lite connects wirelessly to a Mac / iPhone over BLE-MIDI. Power comes from the ATOMIC Battery Base stacked under the AtomS3 Lite](docs/images/connection.en.svg)

## Contents

- [What you need](#what-you-need)
- [Usage](#usage)
- [LED states](#led-states)
- [Supported devices and limitations](#supported-devices-and-limitations)
- [Power](#power)
- [Flashing the firmware](#flashing-the-firmware)
- [Troubleshooting](#troubleshooting)
- [Test status](#test-status)
- [How it works and file layout](#how-it-works-and-file-layout)

## What you need

| Item | Notes |
| :--- | :--- |
| M5Stack AtomS3 Lite | |
| [ATOMIC Battery Base (M5STACK-A151)](https://docs.m5stack.com/en/atom/Atomic_Battery_Base) | Powers the AtomS3 Lite. Required because the USB device does not supply power. See [Power](#power) for other options |
| USB cable | Connects the device to the AtomS3 Lite. It must **support data**. For the P-225: USB-B male ⇄ USB-C male (or a USB-B cable plus a USB-C OTG adapter) |
| Mac (for flashing) | Builds and flashes with PlatformIO. See [Flashing the firmware](#flashing-the-firmware) |

## Usage

With the firmware flashed to the AtomS3 Lite, connect things in this order.

![Startup and connection order: 1. Turn on the USB-MIDI device, 2. Connect it to the AtomS3 Lite with a USB cable, 3. Turn on the battery base (blue blinking), 4. Connect from the Mac / phone over BLE, 5. Solid green means the bridge is running](docs/images/startup.en.svg)

1. Turn on the USB-MIDI device (such as the P-225).
2. Connect the USB-MIDI device to the AtomS3 Lite with the USB cable.
3. Turn on the battery base. The LED **blinks blue** while it waits for a BLE connection, and keeps blinking until something connects.
4. Connect to `USB-BLE MIDI` from a Mac / iPhone (see below).
5. When the LED turns **solid green**, it is ready. Playing a key makes the LED flash white briefly.

### Connecting from a Mac

BLE-MIDI devices do not appear in System Settings > Bluetooth. Connect from **Audio MIDI Setup** instead.

1. Open the Audio MIDI Setup app (`/Applications/Utilities`).
2. Choose Window > Show MIDI Studio.
3. Click the **Bluetooth icon** (Configure Bluetooth) in the MIDI Studio toolbar.
4. Click Connect next to `USB-BLE MIDI` in the list.

Once connected, any MIDI app on the Mac can use it: GarageBand, Logic Pro, Web MIDI in a browser, and so on.

### Connecting from an iPhone / iPad / Android

Connect from the Bluetooth MIDI screen of a BLE-MIDI app, not from the OS Bluetooth settings.

### Switching to another device

Only one device can be connected over BLE at a time. To use another device, disconnect on the current one first, then connect from the new one.

## LED states

![LED colors and states](docs/images/led-states.en.svg)

| LED | State | What to do |
| :--- | :--- | :--- |
| **Blinking blue** | Waiting for a BLE connection | Connect from a Mac / iPhone |
| **Solid yellow** | No USB-MIDI device recognized | Check the device's power and the cable ([Troubleshooting](#troubleshooting)) |
| **Solid cyan** | Only the USB-MIDI device is connected (no BLE) | Reconnect from a Mac / iPhone |
| **Solid green** | Both USB and BLE are connected | Ready to use |
| **White flash** | MIDI sent or received (40 ms) | |
| **Solid red** | The USB host failed to start | Power cycle |
| **Solid purple** | A USB device was found but could not be opened (for example, reading its descriptors failed) | Stays purple even after unplugging the device, so power cycle |

## Supported devices and limitations

| Item | Details |
| :--- | :--- |
| Supported USB devices | Class-compliant (driverless) USB-MIDI devices: digital pianos, MIDI keyboards, pad controllers, and so on |
| Tested | Yamaha P-225 (the `USB TO HOST` port on the back) |
| Unsupported USB devices | Devices that need a vendor driver, and devices that are not USB-MIDI |
| Connections | One USB device and one BLE device at most. USB hubs are not supported |
| Relayed messages | Channel messages (note on/off, control change (such as the sustain pedal), program change, channel pressure, pitch bend), in both directions |
| Not relayed | Polyphonic key pressure, System Exclusive (SysEx), MIDI clock, and system messages such as start/stop |
| BLE device name | Always `USB-BLE MIDI`, whichever device is connected. To change it, edit `ble.begin()` in `src/main.cpp` |

**Bus-powered devices**: The AtomS3 Lite supplies 5 V to the device from its USB port, but that power comes from the battery base. The battery base only provides 5 V / 300 mA, so bus-powered devices may not get enough current to work. Devices with their own power supply, like the P-225, are the safe choice.

**Audio + MIDI composite devices**: Devices that combine USB audio and MIDI, like the P-225, have long USB descriptors and are only recognized by firmware built with PlatformIO (see [Flashing the firmware](#flashing-the-firmware)).

## Power

The AtomS3 Lite's USB-C port is used for the device, so power has to come from somewhere else. The AtomS3 Lite's 5 V line is shared by the USB-C port, the Grove port and the 5V pin on the back, so 5 V fed into any of them powers both the AtomS3 Lite and the USB device.

> [!WARNING]
> **Do not connect a battery or external 5 V while the AtomS3 Lite is connected to a Mac or other computer over USB.** The AtomS3 Lite's 5 V line has no reverse-current diode, so current may flow back into the computer's USB port. Always switch the battery base OFF when flashing.

| Power option | Pros | Cautions |
| :--- | :--- | :--- |
| [ATOMIC Battery Base (M5STACK-A151)](https://docs.m5stack.com/en/atom/Atomic_Battery_Base) | Just stacks on the back pins. Leaves the USB-C port free, no wiring | Small: 200 mAh, 5 V / 300 mA output. Not suited to long sessions or bus-powered devices |
| Power bank / USB charger (through Grove or the back 5V pin) | Lasts a long time | Use a **fixed 5 V output, not USB PD**. Many power banks shut off automatically at low current, so choose one with a low-current (always-on) mode |
| [USB TypeC2Grove power unit (M5STACK-U151)](https://eleshop.jp/shop/g/gN26SMY/) | Supplies up to 5 V / 3 A from USB-C to Grove. Includes a 20 cm cable | Good for leaving next to the piano |
| [Grove converter with USB Type-C (M5STACK-A162)](https://www.switch-science.com/products/10871) | USB-C with overcurrent protection (up to 2 A) | Plugging it in directly collides with the USB-C cable, so a separate Grove cable is needed |

- The [ATOM TailBAT (M5STACK-T001)](https://www.switch-science.com/products/6348) cannot be used because it blocks the USB-C port.
- When powering through the Grove port with your own cable, connect **black = GND, red = 5 V**, and leave yellow (G2) and white (G1) unconnected.
- **Never feed 5 V into the `3V3` pin** on the back header.
- For the device's USB-C cable, choose one with a slim connector housing so it does not collide with the Grove plug.

## Flashing the firmware

Build and flash with PlatformIO on a Mac.

![Connections for flashing: connect the Mac and the AtomS3 Lite with USB-C, battery OFF, USB-MIDI device unplugged](docs/images/flashing.en.svg)

> [!IMPORTANT]
> Before flashing, switch the battery base OFF and unplug the USB-MIDI device.

### Building and flashing with PlatformIO

`platformio.ini` pins [pioarduino](https://github.com/pioarduino/platform-espressif32) **55.03.311** (`arduino-esp32` **3.3.11**) and [ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI) **7.3.1**. `pio` needs **Python 3.10 to 3.14** (it does not build with 3.15).

1. Open this folder in VS Code (PlatformIO / pioarduino extension), or run `pio run` in a terminal to build.
2. Connect the AtomS3 Lite to the Mac with USB-C.
3. Flash with `pio run -t upload`.

**The first build takes about 5 minutes.** To recognize composite devices like the P-225, `custom_sdkconfig` raises the USB control transfer size to 1024 (the default is 256), so pioarduino downloads ESP-IDF 5.5.5 and rebuilds the framework.

> [!NOTE]
> **If the build fails with `ModuleNotFoundError: No module named 'SCons.Tool.FortranCommon'`**: tool-scons 4.8.1, required by the `platform.json` of pioarduino 55.03.311, and ~4.11.1, used by PlatformIO Core 6.2, replace each other during the build. Change `packages."tool-scons"."package-version"` in `~/.platformio/platforms/espressif32/platform.json` to `"4.41101.0"`.

### Flashing again (download mode)

Because this firmware uses USB as a host, the Mac can no longer see a serial port once it is flashed. To flash again, **keep it connected to the Mac with USB-C, hold the reset button on the side for about 2 seconds** until the internal green LED lights, then release it to enter download mode, and flash ([AtomS3-Lite official docs](https://docs.m5stack.com/en/core/AtomS3-Lite)).

### Using the Arduino IDE (does not work with the P-225)

The Arduino IDE board package ships ESP-IDF prebuilt, so the USB control transfer size cannot be changed (256 in esp32 3.3.11). Flashing works, but **Audio + MIDI composite devices such as the P-225 are not recognized** (the LED stays yellow). MIDI-only devices with short descriptors may work. Newer board packages may have a different limit.

1. In the Boards Manager, install `esp32` by Espressif Systems **3.3.11** (3.0.0 or later is required).
2. In the Library Manager, install **ESP32_Host_MIDI 7.3.1**.
3. Open `arduino/usb_ble_midi/usb_ble_midi.ino` and flash with these board settings:
   - **Board**: `M5AtomS3` (or `ESP32S3 Dev Module`, Flash 8MB, PSRAM Disabled)
   - **USB Mode**: `USB-OTG (TinyUSB)`
   - **USB CDC On Boot**: `Disabled`
   - **Partition Scheme**: `8M with spiffs (3MB APP/1.5MB SPIFFS)` or similar

## Troubleshooting

| Symptom | Cause and fix |
| :--- | :--- |
| It does not show up in the Mac's Bluetooth settings | This is normal. Connect from MIDI Studio in Audio MIDI Setup |
| `USB-BLE MIDI` does not appear in Audio MIDI Setup | Another device may be connected (only one at a time). Disconnect it there and the bridge becomes visible again automatically |
| An old name remains from earlier firmware | Firmware before 2026-12-20 used the name `Yamaha P-225 BLE`. If the old name remains in the Bluetooth list in Audio MIDI Setup, remove it and connect to `USB-BLE MIDI` again |
| It was used with an iPhone before and the Mac cannot see it | Old pairing information on the AtomS3 Lite may make it reconnect to the iPhone automatically at startup. See "Clearing pairing information" below |
| It stays solid yellow | No USB-MIDI device is recognized. Check the device's power, the cable (not charge-only), that there is no hub in between, and that the device is driverless. A bus-powered device may not be getting enough power. For composite devices like the P-225, make sure the firmware was built with PlatformIO |
| It turns purple | A device was found but could not be opened. Power cycle. If it keeps happening, make sure you are using the PlatformIO build |
| It turns off partway through | The power bank's auto-off, or the battery base running out |
| Features that use SysEx, such as voice editors, do not work | SysEx is not relayed by design |
| The LED's red and green look swapped | In `setLed()`, change `rgbLedWrite(RGB_LED_PIN, r, g, b)` to `(RGB_LED_PIN, g, r, b)` |

**Clearing pairing information**: `pio run -t upload` does not erase it. Enter download mode, run the following, then flash again (`<port>` is the serial port on the Mac).

```sh
pio pkg exec -p tool-esptoolpy -- esptool.py --port <port> erase-region 0x9000 0x5000
```

`0x9000` to `0xDFFF` is the NVS partition in `default_8MB.csv`.

## Test status

On 2026-12-08, with P-225 (powered by the ATOMIC Battery Base) → AtomS3 Lite → MacBook Air (connected through Audio MIDI Setup), the following was confirmed:

- Note on/off from the keys reaches apps on the Mac
- Notes sent from the Mac to the P-225 (including chords) play

Not yet confirmed:

- Whether velocity and the sustain pedal (CC64) arrive correctly
- Whether long sessions run without disconnects, latency or dropped notes

If running the USB host and BLE together proves unstable, an alternative is to port [esp32-midi-bridge](https://github.com/guitarbeat/esp32-midi-bridge), which has a track record on the ESP32-S3, to the AtomS3 Lite.

## How it works and file layout

### Startup sequence

On the ESP32-S3, starting the USB host first is known to make BLE connections hard to complete. So at startup only BLE begins, and the USB host starts 0.5 seconds after a BLE device connects. It waits for BLE with no time limit. To start the USB host before BLE connects, press the front button (`GPIO41`).

For sending from the Mac / iPhone to the device, the next USB transfer cannot start until the previous one finishes, so up to 64 messages are queued and sent in order (so chords are not dropped). When the USB device is unplugged, the queued messages are discarded.

### File layout

| File | Contents |
| :--- | :--- |
| `platformio.ini` | PlatformIO build settings (pioarduino 55.03.311 / ESP32_Host_MIDI 7.3.1; `custom_sdkconfig` sets the USB control transfer size to 1024) |
| `boards/atoms3-otg.json` | A copy of pioarduino's `m5stack-atoms3` board definition with USB in OTG mode (`ARDUINO_USB_MODE=0`). Setting it in `build_flags` causes redefinition errors when the framework is rebuilt |
| `src/main.cpp` | The firmware |
| `arduino/usb_ble_midi/usb_ble_midi.ino` | Arduino IDE sketch (same content as `src/main.cpp`) |
| `docs/images/` | README diagrams (SVG). `*.en.svg` are the English versions used by this README |

## Trademarks

Yamaha and P-225 are trademarks or registered trademarks of Yamaha Corporation. This project is not affiliated with Yamaha Corporation. The P-225 is mentioned only as the device used for testing.

## License

Released under the [MIT License](LICENSE), with no warranty.

`boards/atoms3-otg.json` is derived from `boards/m5stack-atoms3.json` in [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) (Apache License 2.0), with `ARDUINO_USB_MODE` changed from `1` to `0`.

[ESP32_Host_MIDI](https://github.com/sauloverissimo/ESP32_Host_MIDI) (MIT), [arduino-esp32](https://github.com/espressif/arduino-esp32) (LGPL-2.1) and [ESP-IDF](https://github.com/espressif/esp-idf) (Apache License 2.0) are downloaded at build time and are covered by their own licenses. They are not included in this repository.
