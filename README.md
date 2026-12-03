# Labs16 I2C Bridge
One small Arduino sketch that turns a $5–$13 microcontroller board into a USB to I2C bridge for [UXB-300](https://uxb-300.labs16.com/?utm_source=github&utm_medium=social&utm_campaign=custom-dec&utm_content=readme). The same code runs on the Seeed XIAO RP2040, XIAO RP2350, XIAO ESP32-S3, Adafruit QT Py RP2040 and QT Py ESP32-S3. Plug in the board, connect from the browser as a **Custom** dongle, and control any I2C chip with register-level GUI controls. 5 boards, 1 base, 1 browser.

## 📁 Repository Structure

*   **`/labs16_i2c_bridge/`**: The Arduino sketch.
      *   **`labs16_i2c_bridge.ino`**: The bridge sketch (one file, all boards).
*   **`/firmware/`**: Ready-to-flash files, one per board.
      *   **`xiao-rp2040.uf2`**, **`xiao-rp2350.uf2`**, **`qtpy-rp2040.uf2`**: drag-and-drop files for the RP2040 / RP2350 boards.
      *   **`xiao-esp32s3.bin`**, **`qtpy-esp32s3-n4r2.bin`**, **`qtpy-esp32s3-n8.bin`**: single merged files for the ESP32-S3 boards (flash at 0x0).
*   **`/img`**: Screenshots used in this README.

## 🚀 How to Install

### Method 1: Easy Flash (Recommended)
You don't need the Arduino IDE for this.

**RP2040 / RP2350 boards (XIAO RP2040, XIAO RP2350, QT Py RP2040)**
1. Hold the **BOOT** button while you plug the board in with a USB cable. A drive appears (**RPI-RP2** or **RP2350**).
2. Drag the board's `.uf2` file from `/firmware` onto that drive.
3. The drive disappears and the board restarts running the bridge.

**ESP32-S3 boards (XIAO ESP32-S3, QT Py ESP32-S3)**
1. Open the [ESP Tool web flasher](https://espressif.github.io/esptool-js/) in **Chrome** or **Edge**.
2. Hold **BOOT**, tap **RESET**, let go of **BOOT**, then click **Connect** and pick the board.
3. Add the board's `.bin` file at **Flash Address 0x0** (one file only).
4. Click **Program**. When it finishes, unplug and replug the board (don't hold BOOT).

NOTE: The QT Py ESP32-S3 comes in two versions. Use `qtpy-esp32s3-n4r2.bin` for the 4MB flash / 2MB PSRAM board and `qtpy-esp32s3-n8.bin` for the 8MB no-PSRAM board. The wrong file makes the board restart over and over.

### Method 2: Arduino IDE or arduino-cli (For Developers)
1. Install the board support:
    *   RP2040 / RP2350: **Raspberry Pi Pico/RP2040/RP2350** by Earle Philhower (Boards Manager URL `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`).
    *   ESP32-S3: **esp32** by Espressif (3.x).
2. Install the library **Adafruit NeoPixel**.
3. Open `labs16_i2c_bridge.ino`, pick your board and click **Upload**.
4. ESP32-S3 only: set **Tools > USB CDC On Boot = Enabled**, or the bridge won't be on the USB port.

With arduino-cli (board IDs used for the files in `/firmware`):

| Board | FQBN |
|---|---|
| XIAO RP2040 | `rp2040:rp2040:seeed_xiao_rp2040` |
| XIAO RP2350 | `rp2040:rp2040:seeed_xiao_rp2350` |
| QT Py RP2040 | `rp2040:rp2040:adafruit_qtpy` |
| XIAO ESP32-S3 | `esp32:esp32:XIAO_ESP32S3:USBMode=hwcdc,CDCOnBoot=default` |
| QT Py ESP32-S3 (N4R2) | `esp32:esp32:adafruit_qtpy_esp32s3_n4r2:CDCOnBoot=cdc` |
| QT Py ESP32-S3 (N8) | `esp32:esp32:adafruit_qtpy_esp32s3_nopsram:CDCOnBoot=cdc` |

```
arduino-cli compile -b <FQBN> --export-binaries labs16_i2c_bridge
arduino-cli upload  -b <FQBN> -p /dev/cu.usbmodemXXXX labs16_i2c_bridge
```

## 🛠️ Requirements
*   **Hardware:** one of the boards below, an I2C sensor (example: [Adafruit LPS22](https://www.adafruit.com/product/4633) or [Adafruit BME280](https://www.adafruit.com/product/2652) or [Adafruit BMP280](https://www.adafruit.com/product/2651)), and a cable: [Grove to STEMMA QT](https://www.adafruit.com/product/4528) for the XIAO expansion board, or a STEMMA QT cable for the QT Py.
*   **Software:** Chrome or Edge on desktop. Nothing to install for Method 1.

## 🔌 Boards and I2C Pins

| Board | Chip | Connect the sensor to | SDA / SCL | Status LED |
|---|---|---|---|---|
| Seeed XIAO RP2040 | RP2040 | XIAO expansion board Grove port (D4/D5) | GPIO6 / GPIO7 | RGB (blue = waiting, green = OK, red = error) |
| Seeed XIAO RP2350 | RP2350 | XIAO expansion board Grove port (D4/D5) | GPIO6 / GPIO7 | amber (on = OK, off = error) |
| Seeed XIAO ESP32-S3 | ESP32-S3 | XIAO expansion board Grove port (D4/D5) | GPIO5 / GPIO6 | amber (on = OK, off = error) |
| Adafruit QT Py RP2040 | RP2040 | XIAO expansion board Grove port (edge pins, long headers), or its STEMMA QT port | GPIO22 / GPIO23 (STEMMA), GPIO24 / GPIO25 (edge) | RGB |
| Adafruit QT Py ESP32-S3 | ESP32-S3 | XIAO expansion board Grove port (edge pins, long headers), or its STEMMA QT port | GPIO41 / GPIO40 (STEMMA), GPIO7 / GPIO6 (edge) | RGB |

NOTE: The QT Py boards listen on both the STEMMA QT port and the edge pins, and use whichever one the chip answers on. The XIAO expansion board's own OLED (0x3C) and RTC (0x51) also sit on the bus and answer at those addresses.

NOTE: To seat a QT Py on the XIAO expansion board, solder long header pins so it sits higher, and put Kapton tape on the bottom of the QT Py. Otherwise the expansion board's pogo pins can touch pads on the bottom of the QT Py. Or skip the headers and use the STEMMA QT cable.

## 🧱 Packet Payload Definition
Labs16 Bridge protocol v1 (frozen: later firmware only adds, never changes these bytes). Byte count varies with data length.

             < Byte0 > < Byte1 > < Byte2 > < Byte3 > < Byte4 > ..... < ByteN > → reply < Data > ... < Err >

< Byte0 > = Mode/Size Byte. The High Nibble is 0x0 for a normal transfer, 0xB for a Block transfer or 0xD for a Direct transfer (no register byte). The Low Nibble is the Size (Bytes) of the Data, 1 to 15 (0 = Command, write only, and the `00` specials below).

Example: 0xB2 means Block of length two bytes, 0x04 means non-block of length four bytes, 0xD1 means Direct of length one byte.

< Byte1 > = R/W Byte: Read = 0x72 ('r') and Write = 0x77 ('w')

< Byte2 > = dev-id = 7-bit Device Address for the peripheral (for example 0x5C, not the 8-bit 0xB8/0xB9 form)

< Byte3 > = ADDR = register address in Hex (left out for Direct transfers)

< Byte4:N Bytes > = DATA sent (write) / received (read)

< Err > = ERROR Byte returned last: 0x00 = Success / 0xFF = Failure (NAK, short read or bad packet). On a failed read, only 0xFF is returned.

| Format | Write (send → reply) | Read (send → reply) |
|---|---|---|
| Command | `00 77 dev reg` → `err` | — |
| One Byte | `01 77 dev reg d0` → `err` | `01 72 dev reg` → `d0 err` |
| Two Byte | `02 77 dev reg d0 d1` → `err` | `02 72 dev reg` → `d0 d1 err` |
| Three Byte | `03 77 dev reg d0–d2` → `err` | `03 72 dev reg` → `d0–d2 err` |
| Four Byte | `04 77 dev reg d0–d3` → `err` | `04 72 dev reg` → `d0–d3 err` |
| Four Byte Block | `B4 77 dev reg cnt d0–d3` → `err` | `B4 72 dev reg` → `cnt d0–d3 err` |
| Direct One Byte | `D1 77 dev d0` → `err` | `D1 72 dev` → `d0 err` |
| Direct Two Byte | `D2 77 dev d0 d1` → `err` | `D2 72 dev` → `d0 d1 err` |
| I2C Speed | `73 sel` → `err` (sel `00` = 100 kHz, `01` = 400 kHz, `02` = 1 MHz) | — |
| Bus scan | — | `00 63` → `n a1…an 00` (addresses 0x08–0x77 that answer) |
| Identify | — | `00 69` → `"L16B" 01 01 01 board 00` |

Data sizes 5 to 15 work the same way (`05`…`0F`, `B5`…`BF`, `D3`…`DF`).

Identify reply: `4C 31 36 42` ("L16B"), protocol version `01`, firmware `01 01` (1.1), board id (`01` XIAO RP2040, `02` XIAO RP2350, `03` XIAO ESP32-S3, `04` QT Py RP2040, `05` QT Py ESP32-S3, `00` unknown), then `00`.

NOTE: Byte1 = `67` ('g', GPIO) is reserved for a later version; this firmware answers `FF`.

Example: reading the LPS22 WHO_AM_I register (0x0F) at address 0x5C sends `01 72 5C 0F` and returns `B1 00`.

## 🧩 UXB-300 Custom Packet Formats (Pkt Builder)

The bridge is used as a **Custom** dongle (USB Serial Port). UXB-300 needs to know the packet layout above, which you set up once per project in **Pkt Builder > Protocols**.

NOTE: The built-in (factory) formats such as **One Byte** send a different layout on the Custom dongle (8-bit address, no mode or R/W byte), so the bridge answers 0xFF. Replace them: click the eye icon to hide the factory format, click **+**, choose **Register**, and give the new format exactly the same name. Every register that used the old format then uses yours.

**One Byte** (used by most 8-bit registers)

![One Byte format in Pkt Builder](img/pkt-builder-one-byte.png)

| # | Dir | Type | Size | Data | Notes |
|---|---|---|---|---|---|
| Send 1 | xmit | constant | 2 | `01 77` | mode (normal, 1 byte) + write |
| Send 2 | xmit | func | 1 | `dev-id` | 7-bit address, **not** `i2c-wr` |
| Send 3 | xmit | addr | 1 | | register |
| Send 4 | xmit | data | 1 | | value to write |
| Send 5 | recv | constant | 1 | `00` | error byte |
| Fetch 1 | xmit | constant | 2 | `01 72` | mode (normal, 1 byte) + read |
| Fetch 2 | xmit | func | 1 | `dev-id` | 7-bit address, **not** `i2c-rd` |
| Fetch 3 | xmit | addr | 1 | | register |
| Fetch 4 | recv | data | 1 | | value read |
| Fetch 5 | recv | constant | 1 | `00` | error byte |

**Two, Three and Four Byte:** same fields, with the first constant `02 77` / `02 72`, `03 …` or `04 …` and data size 2, 3 or 4.

**Command:** Send only: constant `00 77`, func `dev-id`, addr, then recv constant `00`.

**Four Byte Block:** constant `B4 77` / `B4 72`, then as Four Byte, with one extra byte (the count) before the data in both directions: xmit Data size 1 before the data on Send, recv Reserved size 1 before the data on Fetch.

**Direct One Byte** (no register address): Send: constant `D1 77`, func `dev-id`, data size 1, recv constant `00`. Fetch: constant `D1 72`, func `dev-id`, recv data size 1, recv constant `00`. **Direct Two Byte:** the same with `D2` and data size 2.

NOTE: UXB-300 doesn't check the error byte yet. If a read fails, the bridge sends only 0xFF and UXB-300 waits about 1 second before giving up. The status LED shows the error right away.

## 🎚️ GUI Control

The [UXB-300](https://uxb-300.labs16.com/?utm_source=github&utm_medium=social&utm_campaign=custom-dec&utm_content=readme) is a browser based GUI builder that lets you wire up register-level controls with any target IC.

## 🧪 Try it with a BMP280

1. Open the [BMP280 example project](https://apps.labs16.com/lightwoheat/Custom_I2C_BMP280?utm_source=github&utm_medium=social&utm_campaign=custom-dec&utm_content=readme-bmp280) in Chrome or Edge.
2. Plug in your board, click **Connect**, and select your board from the list.
3. Click **Read All** once. This loads the calibration values.
4. Write **0x27** to **CTRL_MEAS (0xF4)** to switch the BMP280 to Normal mode.
5. Turn **Polling** on. Temperature and pressure update about every 500 ms.

![UXBIMAGE](img/uxb300-live.png)

## 📜 License
MIT License, © 2026 Labs16. See [LICENSE](LICENSE). Feel free to use, modify and share it.
