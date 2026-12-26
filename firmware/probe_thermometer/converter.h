// Reads the probe through one of two converter chips: MAX31856 for a thermocouple, MAX31865 for a
// PT100. The sketch finds out by itself which one is there. The converter has power only while it
// measures, because a MAX31865 takes more than 1 mA even when it does nothing. Its lines then pass
// through gates (74HC125 or 74LVC1G125), so that it can't disturb the radio on the same lines.
// Register numbers follow the chips' data sheets and Adafruit's libraries for them (BSD licence).
#pragma once
#include <Arduino.h>
#include <SPI.h>

#include "config.h"
#include "probe_logic.h"

constexpr uint8_t PIN_CONVERTER_SELECT = D6;  // LOW: the converter listens and may answer
constexpr uint8_t PIN_CONVERTER_POWER = D7;   // LOW: power, and its lines are joined to the radio's

class Converter {
 public:
  enum Kind : uint8_t { kNone, kThermocouple, kPlatinum };

  void prepare() {
    digitalWrite(PIN_CONVERTER_SELECT, HIGH);
    pinMode(PIN_CONVERTER_SELECT, OUTPUT);
    digitalWrite(PIN_CONVERTER_POWER, HIGH);
    pinMode(PIN_CONVERTER_POWER, OUTPUT);
  }

  // Takes about a third of a second. Everything is set up afresh each time, so a disturbed chip
  // can't stay disturbed.
  probe::Sample read(int32_t probeType) {
    probe::Sample s;
    SPI.begin();  // does nothing if the radio has done it already
    digitalWrite(PIN_CONVERTER_POWER, LOW);
    delay(60);
    kind_ = find();
    if (kind_ == kThermocouple) readThermocouple(probe::converterType(probeType), s);
    if (kind_ == kPlatinum) readPlatinum(s);
    digitalWrite(PIN_CONVERTER_SELECT, HIGH);
    digitalWrite(PIN_CONVERTER_POWER, HIGH);
    return s;
  }

  Kind kind() const { return kind_; }
  uint8_t faultBits() const { return faultBits_; }  // for whoever looks for the reason over USB

 private:
  uint32_t get(uint8_t reg, uint8_t bytes) {
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
    digitalWrite(PIN_CONVERTER_SELECT, LOW);
    delayMicroseconds(2);
    SPI.transfer(reg);
    uint32_t v = 0;
    while (bytes--) v = v << 8 | SPI.transfer(0);
    digitalWrite(PIN_CONVERTER_SELECT, HIGH);
    SPI.endTransaction();
    return v;
  }
  void put(uint8_t reg, uint8_t value) {
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
    digitalWrite(PIN_CONVERTER_SELECT, LOW);
    delayMicroseconds(2);
    SPI.transfer(reg | 0x80);
    SPI.transfer(value);
    digitalWrite(PIN_CONVERTER_SELECT, HIGH);
    SPI.endTransaction();
  }

  // Three registers have other values after power-up in the two chips, and a missing chip gives
  // the same bit all the time.
  Kind find() {
    const uint32_t v = get(3, 3);
    if (v == 0x7FC07F) return kThermocouple;
    if (v == 0xFFFF00) return kPlatinum;
    faultBits_ = 0;
    return kNone;
  }

  // ---------- MAX31856 ----------
  static constexpr uint8_t CR0 = 0, CR1 = 1, MASK = 2, COLD = 0x0A, HOT = 0x0C, STATUS = 0x0F;
  static constexpr uint8_t ONE_SHOT = 0x40, CHECK_OPEN = 0x10, HZ50 = 0x01;
  // Out of the cold or hot end's range, too high or low a voltage, or a broken wire
  static constexpr uint8_t TC_BROKEN = 0x80 | 0x40 | 0x02 | 0x01;

  void readThermocouple(uint8_t type, probe::Sample& s) {
    put(CR0, CHECK_OPEN | HZ50);
    put(CR1, type);
    if (get(CR1, 1) != type) return;
    put(CR0, ONE_SHOT | CHECK_OPEN | HZ50);
    // 185 ms at most by the data sheet, and a little more for the broken wire check
    const uint32_t start = millis();
    delay(190);
    while (get(CR0, 1) & ONE_SHOT) {
      if (millis() - start > 500) return;
      delay(5);
    }
    faultBits_ = get(STATUS, 1);
    // The cold end is valid even with a broken probe: it is the chip's own temperature
    if (!(faultBits_ & 0x80)) {
      s.hasCase = true;
      s.caseTenths = probe::tenths(static_cast<int16_t>(get(COLD, 2)) / 256.0f);
    }
    if (faultBits_ & TC_BROKEN) return;
    int32_t raw = get(HOT, 3);  // 19 bits in front, 1/128 degree
    if (raw & 0x800000) raw -= 0x1000000;
    s.tenths = probe::tenths((raw >> 5) / 128.0f);
    s.good = true;
  }

  // ---------- MAX31865 ----------
  static constexpr uint8_t CONFIG = 0, RATIO = 1, RTD_FAULTS = 7;
  static constexpr uint8_t BIAS = 0x80, ONE_CONVERSION = 0x20, THREE_WIRES = 0x10, CHECK_1 = 0x08, CHECK_2 = 0x0C, CLEAR = 0x02;

  void readPlatinum(probe::Sample& s) {
    constexpr uint8_t ON = BIAS | THREE_WIRES | HZ50;
    put(CONFIG, ON | CLEAR);
    if ((get(CONFIG, 1) & ON) != ON) return;
    delay(10);  // the filter in front of the chip fills up
    // The two halves of the check for broken and shorted wires, with time to settle after each
    put(CONFIG, ON | CHECK_1);
    delay(2);
    put(CONFIG, ON | CHECK_2);
    delay(2);
    faultBits_ = get(RTD_FAULTS, 1);
    if (faultBits_ & 0xFC) return;
    put(CONFIG, ON);
    delay(10);
    put(CONFIG, ON | ONE_CONVERSION);
    delay(80);  // 66 ms at most by the data sheet
    if (get(CONFIG, 1) & ONE_CONVERSION) return;
    const uint16_t raw = get(RATIO, 2);
    faultBits_ = get(RTD_FAULTS, 1);
    if ((raw & 1) || (faultBits_ & 0xFC)) return;
    float celsius;
    if (!probe::platinum((raw >> 1) / 32768.0f * RTD_REFERENCE_OHM, RTD_ZERO_OHM, celsius)) return;
    s.tenths = probe::tenths(celsius);
    s.good = true;
  }

  Kind kind_ = kNone;
  uint8_t faultBits_ = 0;
};
