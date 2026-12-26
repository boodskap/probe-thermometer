// A pretend MAX31856 or MAX31865 behind the gates. It forgets everything when its power goes, answers
// only while it is selected, and needs its real time for a conversion.
#pragma once
#include "Arduino.h"

enum { MSBFIRST = 1, SPI_MODE1 = 1 };
struct SPISettings {
  SPISettings(uint32_t, uint8_t, uint8_t mode) : mode(mode) {}
  uint8_t mode;
};

struct FakeChip {
  enum Kind { kMissing, kMax31856, kMax31865 } kind = kMax31856;
  double celsius = 25, coldC = 30;  // thermocouple: what the chip works out by itself
  double ohm = 110;                 // PT100
  bool broken = false;              // open wire
  bool stuck = false;               // never finishes a conversion
  uint8_t type = 0;                 // the thermocouple type that the sketch asked for

  uint8_t reg[16] = {};
  bool powered = false, selected = false;
  int at = -1;
  bool writing = false;
  uint32_t readyAt = 0, fault1At = 0;
  int wrongUse = 0;                 // things a real chip would not forgive

  void power(bool on) {
    if (on == powered) return;
    powered = on;
    memset(reg, 0, sizeof(reg));
    if (kind == kMax31856) {
      const uint8_t start[16] = {0x00, 0x03, 0xFF, 0x7F, 0xC0, 0x7F, 0xFF, 0x80};
      memcpy(reg, start, 16);
    } else if (kind == kMax31865) {
      reg[3] = reg[4] = 0xFF;
    }
  }
  void select(bool on) {
    selected = on;
    at = -1;
  }
  void finish() {
    const uint8_t oneShot = kind == kMax31856 ? 0x40 : 0x20;
    if (!(reg[0] & oneShot) || stuck || fakeMs < readyAt) return;
    reg[0] &= ~oneShot;
    if (kind == kMax31856) {
      type = reg[1];
      if (!(reg[0] & 0x10)) wrongUse++;  // open wires are not looked for
      reg[0x0F] = broken ? 0x01 : 0;
      const int16_t cold = static_cast<int16_t>(lround(coldC * 64) * 4);
      reg[0x0A] = cold >> 8;
      reg[0x0B] = cold & 0xFF;
      // Without a probe the chip still puts out a number: the sketch must not believe it
      const int32_t hot = static_cast<int32_t>(lround((broken ? 1372 : celsius) * 128)) * 32;
      reg[0x0C] = hot >> 16;
      reg[0x0D] = hot >> 8;
      reg[0x0E] = hot & 0xE0;
    } else {
      const uint16_t code = static_cast<uint16_t>(lround((broken ? 429.9 : ohm) / 430.0 * 32768));
      reg[1] = code >> 7;
      reg[2] = code << 1;
    }
  }
  uint8_t transfer(uint8_t out) {
    if (!powered || kind == kMissing) return 0;
    if (!selected) {
      wrongUse++;
      return 0;
    }
    finish();
    if (at < 0) {
      writing = out & 0x80;
      at = out & 0x7F;
      return 0;
    }
    const int r = at++ & 0x0F;
    if (!writing) return reg[r];
    const bool wasBiased = reg[0] & 0x80;
    reg[r] = out;
    if (r != 0) return 0;
    if (kind == kMax31856 && (out & 0x40)) readyAt = fakeMs + 185 + 40;
    if (kind == kMax31865) {
      if (out & 0x02) reg[7] = 0;
      if ((out & 0x0C) == 0x08) fault1At = fakeMs;
      if ((out & 0x0C) == 0x0C) {
        if (fakeMs - fault1At < 1) wrongUse++;
        if (broken) reg[7] = 0x10;
      }
      reg[0] &= ~0x0E;
      if (out & 0x20) {
        if (!wasBiased) wrongUse++;
        readyAt = fakeMs + 66;
      }
    }
    return 0;
  }
};
extern FakeChip fakeChip;

class FakeSpi {
 public:
  void begin() {}
  void beginTransaction(SPISettings s) { if (s.mode != SPI_MODE1) fakeChip.wrongUse++; }
  void endTransaction() {}
  uint8_t transfer(uint8_t v) { return fakeChip.transfer(v); }
};
static FakeSpi SPI;
