// What the probe thermometer decides: when a reading can be believed, when to warn and when to beep.
// It uses no Arduino code, so it can also be tested on a computer. Times are millis(), and only
// differences are used, so it does not matter that they start again after 49 days.
// Temperatures are tenths of a degree Celsius.
#pragma once
#include <math.h>
#include <stdint.h>

namespace probe {

constexpr uint32_t kMinute = 60000;
constexpr int32_t kBackBy = 10;        // this far inside a limit before a warning ends
constexpr int32_t kCaseBackBy = 30;    // the same for the case's own temperature
constexpr uint8_t kBadInARow = 3;      // so many failed readings in a row are a broken probe
constexpr uint8_t kGoodInARow = 2;     // and so many good ones a repaired one

// One try to read the probe.
struct Sample {
  bool good = false;      // the converter answered and found nothing wrong
  int32_t tenths = 0;     // the probe, only if good
  bool hasCase = false;   // a thermocouple's converter also measures the case, at the terminals
  int32_t caseTenths = 0;
};

struct Limits {
  int32_t high, low;
  uint32_t delayMs;
};

class Watch {
 public:
  void take(const Sample& s, uint32_t now, const Limits& limits) {
    if (!s.good) {
      good_ = 0;
      if (bad_ < kBadInARow) bad_++;
      if (bad_ >= kBadInARow) fault_ = true;
      return;  // a warning that is on stays on: nobody knows that it is over
    }
    bad_ = 0;
    if (good_ < kGoodInARow) good_++;
    if (fault_ && good_ < kGoodInARow) return;
    fault_ = false;
    temperature_ = s.tenths;
    known_ = true;
    if (!hasPeaks_ || s.tenths > warmest_) warmest_ = s.tenths;
    if (!hasPeaks_ || s.tenths < coldest_) coldest_ = s.tenths;
    hasPeaks_ = true;
    follow(s.tenths, now, limits);
  }

  // The unit's own temperature. Its plastic and its battery must stay cool.
  void takeCase(int32_t tenths, int32_t hot) {
    caseHot_ = tenths > (caseHot_ ? hot - kCaseBackBy : hot);
    case_ = tenths;
  }

  // The number may only be told while the probe is believed. Before the first good reading there is none.
  bool hasReading() const { return known_ && !fault_ && bad_ == 0; }
  int32_t temperature() const { return temperature_; }
  int32_t caseTemperature() const { return case_; }
  bool hasPeaks() const { return hasPeaks_; }
  int32_t warmest() const { return warmest_; }
  int32_t coldest() const { return coldest_; }
  // A report with the highest and lowest value has arrived: collect new ones.
  void forgetPeaks() { hasPeaks_ = false; }

  bool fault() const { return fault_; }
  bool trying() const { return bad_ > 0 && !fault_; }  // failed just now: look again soon
  bool outside() const { return warning_; }
  bool caseHot() const { return caseHot_; }
  bool alarm() const { return warning_ || caseHot_; }

 private:
  void follow(int32_t t, uint32_t now, const Limits& l) {
    // Once outside, it has to come a little way back in.
    const bool above = t > (outside_ && above_ ? l.high - kBackBy : l.high);
    const bool below = !above && t < (outside_ && !above_ ? l.low + kBackBy : l.low);
    if (!above && !below) {
      outside_ = warning_ = false;
      return;
    }
    if (!outside_ || above_ != above) {
      outside_ = true;
      above_ = above;
      warning_ = false;
      since_ = now;
    }
    if (now - since_ >= l.delayMs) warning_ = true;
  }

  uint8_t bad_ = 0, good_ = 0;
  bool fault_ = false, known_ = false, hasPeaks_ = false, caseHot_ = false;
  bool outside_ = false, above_ = false, warning_ = false;
  int32_t temperature_ = 0, warmest_ = 0, coldest_ = 0, case_ = 0;
  uint32_t since_ = 0;
};

// When to beep. Every minute at first, every ten minutes after a quarter of an hour.
class Beeper {
 public:
  static constexpr uint32_t kOftenFor = 15 * kMinute;
  static constexpr uint32_t kSeldom = 10 * kMinute;

  // How many times to beep now: 4 when the unit itself is too hot, 3 outside the limits, 2 for a
  // broken probe, 0 for not now.
  int beeps(bool caseHot, bool outside, bool fault, uint32_t now) {
    const int kind = caseHot ? 4 : outside ? 3 : fault ? 2 : 0;
    if (kind == 0) {
      kind_ = 0;
      return 0;
    }
    if (kind != kind_) {
      kind_ = kind;
      since_ = now;
    } else if (now - lastAt_ < (now - since_ < kOftenFor ? kMinute : kSeldom)) {
      return 0;
    }
    lastAt_ = now;
    return kind;
  }

 private:
  int kind_ = 0;
  uint32_t since_ = 0, lastAt_ = 0;
};

// Resistance of a platinum probe to degrees, by the formula of IEC 60751 (-200 to 850 °C).
// Returns false when no working probe can have that resistance.
inline bool platinum(float ohm, float zeroOhm, float& celsius) {
  constexpr double A = 3.9083e-3, B = -5.775e-7, C = -4.183e-12;
  const double w = static_cast<double>(ohm) / zeroOhm;
  if (!(w >= 0.1849 && w <= 3.905)) return false;  // -200.1 and 850.1 °C
  double t = (-A + sqrt(A * A - 4 * B * (1 - w))) / (2 * B);
  if (w < 1) {
    // Below zero there is one more term. A few of Newton's steps from the first guess are enough.
    for (int i = 0; i < 6; i++) {
      const double f = 1 + A * t + B * t * t + C * (t - 100) * t * t * t - w;
      const double slope = A + 2 * B * t + C * (4 * t * t * t - 300 * t * t);
      t -= f / slope;
    }
  }
  celsius = static_cast<float>(t);
  return true;
}

// The setting probe_type to the number that the MAX31856 uses.
inline uint8_t converterType(int32_t probeType) {
  // K, J, T, N, E, R, S, B on our side
  constexpr uint8_t types[] = {3, 2, 7, 4, 1, 5, 6, 0};
  return types[probeType >= 1 && probeType <= 8 ? probeType - 1 : 0];
}

inline int32_t tenths(float celsius) { return static_cast<int32_t>(lroundf(celsius * 10)); }

}  // namespace probe
