// Labs16 I2C Bridge
// USB serial to I2C bridge for UXB-300 / UXB-500 (Custom dongle, USB Serial Port).
// One sketch for XIAO RP2040, XIAO RP2350, XIAO ESP32-S3, QT Py RP2040 and QT Py ESP32-S3.
// I2C port: XIAO boards use D4 = SDA, D5 = SCL (expansion board Grove port; Wire, or Wire1 on the XIAO RP2350).
//           QT Py boards run both buses: edge pins (Wire, e.g. seated on the XIAO expansion board)
//           and the STEMMA QT connector (Wire1: RP2040 GPIO22/23, ESP32-S3 GPIO41/40). Each device
//           address uses whichever bus ACKs it (probed on first use and after a failed transfer).
//
// Labs16 Bridge protocol v1 (frozen). Packet: mode op dev [reg] data...   reply: data... err
//   mode: high nibble 0x0 = normal, 0xB = block, 0xD = direct (no reg byte);
//         low nibble = data size n, 1..15 (0 only for Command and the 00 specials below)
//   op:   'r' (0x72) read, 'w' (0x77) write
//   dev:  7-bit I2C address, reg: register address
//   err:  0x00 = OK, 0xFF = error (NAK, short read, bad or unknown packet)
//   Normal write:   0n 77 dev reg d0..          -> err
//   Normal read:    0n 72 dev reg               -> d0.. err
//   Command:        00 77 dev reg               -> err
//   Block write:    Bn 77 dev reg cnt d0..      -> err   (cnt byte sent before the n data bytes)
//   Block read:     Bn 72 dev reg               -> cnt d0.. err
//   Direct write:   Dn 77 dev d0..              -> err   (no register byte)
//   Direct read:    Dn 72 dev                   -> d0.. err
//   I2C speed:      73 sel                      -> err   (sel 00 = 100 kHz, 01 = 400 kHz, 02 = 1 MHz)
//   Bus scan:       00 63                       -> n a1..an 00   (addresses 0x08-0x77 that ACK)
//   Identify:       00 69                       -> 'L' '1' '6' 'B' proto major minor board 00
//   GPIO (0x67):    reserved for a later protocol version; replies FF
//
// Status LED: green = last transfer OK, red = error, blue = waiting after power-up.
// ESP32-S3 boards: build with "USB CDC On Boot" enabled, or Serial is not on USB.

#include <Arduino.h>
#include <Wire.h>

#define BRIDGE_VERSION "1.1"
#define PROTOCOL_VERSION 1
#define FW_MAJOR 1
#define FW_MINOR 1
#define MAX_DATA 15

// Board id reported by Identify.
#if defined(ARDUINO_SEEED_XIAO_RP2040)
  #define BOARD_ID 1
#elif defined(ARDUINO_SEEED_XIAO_RP2350)
  #define BOARD_ID 2
#elif defined(ARDUINO_XIAO_ESP32S3)
  #define BOARD_ID 3
#elif defined(ARDUINO_ADAFRUIT_QTPY_RP2040)
  #define BOARD_ID 4
#elif defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_NOPSRAM) || defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_N4R2)
  #define BOARD_ID 5
#else
  #define BOARD_ID 0
#endif

enum Status { ST_WAITING, ST_OK, ST_ERR };

// All I2C goes through `bus`, chosen per transfer by pickBus(dev).
//   XIAO RP2350: D4/D5 (GPIO6/GPIO7, Grove port) are I2C1 = Wire1; Wire is GPIO16/GPIO17 there.
//   Other XIAO boards: Wire (D4/D5).
//   QT Py RP2040: Wire = edge pins SDA GPIO24 / SCL GPIO25; Wire1 = STEMMA QT GPIO22 / GPIO23.
//   QT Py ESP32-S3 (both variants): Wire = edge pins SDA GPIO7 / SCL GPIO6; Wire1 = STEMMA QT SDA1 GPIO41 / SCL1 GPIO40.
#if defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_NOPSRAM) || defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_N4R2) || defined(ARDUINO_ADAFRUIT_QTPY_RP2040)
  #define DUAL_BUS 1
#endif

#if defined(DUAL_BUS)
  TwoWire *bus = &Wire1;
  static uint8_t busFor[128];  // per address: 0 = not known, 1 = Wire1 (STEMMA QT), 2 = Wire (edge pins)

  static bool acks(TwoWire &w, uint8_t dev) {
    w.beginTransmission(dev);
    return w.endTransmission() == 0;
  }

  // Point `bus` at the bus that has dev. Returns false when neither bus ACKs.
  bool pickBus(int dev) {
    if (dev < 0 || dev > 0x7F) return false;
    if (busFor[dev] == 0) {
      if (acks(Wire1, (uint8_t)dev)) busFor[dev] = 1;
      else if (acks(Wire, (uint8_t)dev)) busFor[dev] = 2;
      else return false;
    }
    bus = busFor[dev] == 1 ? &Wire1 : &Wire;
    return true;
  }

  // After a failed transfer, probe dev again next time (cable may have moved).
  void forgetBus(int dev) { if (dev >= 0 && dev <= 0x7F) busFor[dev] = 0; }

  void busBegin() {
  #if defined(ARDUINO_ARCH_ESP32)
    Wire.begin();             // SDA / SCL (edge pins)
    Wire1.begin(SDA1, SCL1);  // STEMMA QT
  #else
    Wire.begin();             // PIN_WIRE0_SDA / SCL (edge pins)
    Wire1.begin();            // PIN_WIRE1_SDA / SCL (STEMMA QT)
  #endif
  }
  void busSetClock(uint32_t hz) { Wire.setClock(hz); Wire1.setClock(hz); }

  // Bus scan: both buses, deduped; remembers which bus each address is on.
  bool scanAck(uint8_t a) {
    if (acks(Wire1, a)) { busFor[a] = 1; return true; }
    if (acks(Wire, a))  { busFor[a] = 2; return true; }
    busFor[a] = 0;
    return false;
  }
#else
  #if defined(ARDUINO_SEEED_XIAO_RP2350)
    TwoWire *bus = &Wire1;
  #else
    TwoWire *bus = &Wire;
  #endif
  bool pickBus(int) { return true; }
  void forgetBus(int) {}
  void busBegin() { bus->begin(); }  // variant's pins for that bus
  void busSetClock(uint32_t hz) { bus->setClock(hz); }
  bool scanAck(uint8_t a) {
    bus->beginTransmission(a);
    return bus->endTransmission() == 0;
  }
#endif

#if defined(PIN_NEOPIXEL)
  #include <Adafruit_NeoPixel.h>
  Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
  #define HAS_PIXEL 1
#endif

// XIAO ESP32-S3 and XIAO RP2350 user LEDs are on when the pin is LOW.
#if defined(ARDUINO_XIAO_ESP32S3) || defined(ARDUINO_SEEED_XIAO_RP2350)
  #define LED_ON LOW
  #define LED_OFF HIGH
#else
  #define LED_ON HIGH
  #define LED_OFF LOW
#endif

static const uint32_t BYTE_TIMEOUT_MS = 100;  // give up on a half-sent packet
static uint32_t i2cSpeed = 100000;


void showStatus(Status s) {
#if defined(HAS_PIXEL)
  uint32_t c = s == ST_OK ? pixel.Color(0, 24, 0) : s == ST_ERR ? pixel.Color(24, 0, 0) : pixel.Color(0, 0, 24);
  pixel.setPixelColor(0, c);
  pixel.show();
#elif defined(LED_BUILTIN)
  // One-color LED: on = OK, off = error, slow blink handled in loop() while waiting.
  digitalWrite(LED_BUILTIN, s == ST_ERR ? LED_OFF : LED_ON);
#endif
}

// Read one byte, waiting up to BYTE_TIMEOUT_MS. Returns -1 on timeout.
int readByte() {
  uint32_t start = millis();
  while (!Serial.available()) {
    if (millis() - start > BYTE_TIMEOUT_MS) return -1;
  }
  return Serial.read();
}

void reply(bool ok) {
  Serial.write(ok ? (uint8_t)0x00 : (uint8_t)0xFF);
  showStatus(ok ? ST_OK : ST_ERR);
}

bool setI2CSpeed(int sel) {
  switch (sel) {
    case 0x00: i2cSpeed = 100000; break;
    case 0x01: i2cSpeed = 400000; break;
    case 0x02: i2cSpeed = 1000000; break;
    default: return false;
  }
  busSetClock(i2cSpeed);
  return true;
}

void setup() {
#if defined(HAS_PIXEL)
  #if defined(NEOPIXEL_POWER)
    pinMode(NEOPIXEL_POWER, OUTPUT);
    digitalWrite(NEOPIXEL_POWER, HIGH);
  #endif
  pixel.begin();
#elif defined(LED_BUILTIN)
  pinMode(LED_BUILTIN, OUTPUT);
#endif
  showStatus(ST_WAITING);

  Serial.begin(115200);  // native USB ignores the baud rate
  busBegin();
  busSetClock(i2cSpeed);
}

void loop() {
  if (!Serial.available()) return;
  uint8_t hdr = Serial.read();

  // I2C speed: 's' sel
  if (hdr == 's') {
    int sel = readByte();
    reply(sel >= 0 && setI2CSpeed(sel));
    return;
  }

  uint8_t kind = hdr & 0xF0;
  bool block = kind == 0xB0;
  bool direct = kind == 0xD0;
  uint8_t len = hdr & 0x0F;
  if ((kind != 0x00 && !block && !direct) || ((block || direct) && len == 0)) {
    reply(false);
    return;
  }

  int op = readByte();
  if (op < 0) { reply(false); return; }

  // 00 specials: bus scan, identify (no further bytes)
  if (hdr == 0x00 && op == 'c') {
    uint8_t found[0x78 - 0x08];
    uint8_t cnt = 0;
    for (uint8_t a = 0x08; a <= 0x77; a++) if (scanAck(a)) found[cnt++] = a;
    Serial.write(cnt);
    Serial.write(found, cnt);
    reply(true);
    return;
  }
  if (hdr == 0x00 && op == 'i') {
    const uint8_t id[] = {'L', '1', '6', 'B', PROTOCOL_VERSION, FW_MAJOR, FW_MINOR, BOARD_ID};
    Serial.write(id, sizeof(id));
    reply(true);
    return;
  }
  // GPIO (0x67) reserved: drain the rest of the packet, then FF
  if (op == 'g') {
    while (readByte() >= 0) {}
    reply(false);
    return;
  }

  int dev = readByte();
  int reg = direct ? 0 : readByte();
  if (dev < 0 || reg < 0 || (op != 'r' && op != 'w')) {
    reply(false);
    return;
  }

  if (op == 'w') {
    uint8_t buf[MAX_DATA + 1];
    uint8_t n = block ? len + 1 : len;  // block write sends a count byte first
    for (uint8_t i = 0; i < n; i++) {
      int b = readByte();
      if (b < 0) { reply(false); return; }
      buf[i] = (uint8_t)b;
    }
    if (!pickBus(dev)) { reply(false); return; }
    bus->beginTransmission((uint8_t)dev);
    if (!direct) bus->write((uint8_t)reg);
    bus->write(buf, n);
    bool ok = bus->endTransmission() == 0;
    if (!ok) forgetBus(dev);
    reply(ok);
    return;
  }

  // Read
  if (len == 0) { reply(false); return; }
  if (!pickBus(dev)) { reply(false); return; }
  if (!direct) {
    bus->beginTransmission((uint8_t)dev);
    bus->write((uint8_t)reg);
    if (bus->endTransmission(false) != 0) { forgetBus(dev); reply(false); return; }
  }
  uint8_t n = block ? len + 1 : len;  // block read returns a count byte first
  if (bus->requestFrom((uint8_t)dev, n) != n) {
    while (bus->available()) bus->read();
    forgetBus(dev);
    reply(false);
    return;
  }
  for (uint8_t i = 0; i < n; i++) Serial.write((uint8_t)bus->read());
  reply(true);
}
