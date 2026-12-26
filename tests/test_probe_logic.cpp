// Checks the decisions of the probe thermometer. Runs on a computer: tests/run.sh
#include "../firmware/probe_thermometer/probe_logic.h"

#include <cstdio>
#include <initializer_list>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

using namespace probe;

static Sample good(int32_t tenths) {
  Sample s;
  s.good = true;
  s.tenths = tenths;
  return s;
}

static void platinumTable() {
  // Values of the IEC 60751 table for a PT100
  const struct { float ohm, celsius; } table[] = {{18.52f, -200}, {39.72f, -150}, {60.26f, -100}, {80.31f, -50}, {100.00f, 0},
                                                  {119.40f, 50}, {138.51f, 100}, {175.86f, 200}, {247.09f, 400}, {313.71f, 600}, {390.48f, 850}};
  for (const auto& row : table) {
    float c = 999;
    CHECK(platinum(row.ohm, 100, c));
    CHECK(fabsf(c - row.celsius) < 0.05f);
    CHECK(platinum(row.ohm * 10, 1000, c) && fabsf(c - row.celsius) < 0.05f);
  }
  float c;
  for (float ohm : {0.0f, 5.0f, 17.9f, 395.0f, 430.0f, 10000.0f, -3.0f, NAN}) CHECK(!platinum(ohm, 100, c));
}

static void limitsAndDelay() {
  Watch w;
  const Limits l = {10000, -500, 5 * kMinute};
  uint32_t now = 0xFFFFFFFF - 3 * kMinute;  // the clock starts again in the middle
  w.take(good(10000), now, l);
  CHECK(w.hasReading() && !w.alarm());  // at the limit is not above it
  w.take(good(10001), now, l);
  w.take(good(10050), now += 4 * kMinute, l);
  CHECK(!w.alarm());
  w.take(good(10050), now += kMinute, l);
  CHECK(w.alarm());
  w.take(good(9995), now += kMinute, l);
  CHECK(w.alarm());  // not far enough back
  w.take(good(9989), now += kMinute, l);
  CHECK(!w.alarm());
  CHECK(w.warmest() == 10050 && w.coldest() == 9989);
  // Straight from too hot to too cold: a new time starts
  w.take(good(10050), now += kMinute, l);
  w.take(good(-600), now += 4 * kMinute, l);
  w.take(good(-600), now += 4 * kMinute, l);
  CHECK(!w.alarm());
  w.take(good(-600), now += kMinute, l);
  CHECK(w.alarm());
  w.take(good(-489), now += kMinute, l);
  CHECK(!w.alarm());
}

static void brokenProbe() {
  Watch w;
  const Limits l = {10000, -2700, kMinute};
  CHECK(!w.hasReading() && !w.fault());
  w.take(Sample(), 0, l);
  CHECK(!w.hasReading() && !w.fault() && w.trying());
  w.take(good(250), 0, l);
  CHECK(w.hasReading() && !w.trying());
  // Too hot, and then the probe burns through: the warning stays, the number goes
  w.take(good(12000), 0, l);
  w.take(good(12000), kMinute, l);
  CHECK(w.alarm());
  for (int i = 0; i < 3; i++) {
    CHECK(!w.fault());
    w.take(Sample(), 2 * kMinute, l);
    CHECK(!w.hasReading());
  }
  CHECK(w.fault() && w.alarm() && !w.trying());
  // One lucky reading does not make it whole
  w.take(good(260), 3 * kMinute, l);
  CHECK(w.fault() && !w.hasReading() && w.alarm());
  w.take(Sample(), 4 * kMinute, l);
  w.take(good(260), 5 * kMinute, l);
  CHECK(w.fault());
  w.take(good(260), 6 * kMinute, l);
  CHECK(!w.fault() && w.hasReading() && !w.alarm() && w.temperature() == 260);
}

static void hotCase() {
  Watch w;
  w.takeCase(500, 500);
  CHECK(!w.alarm());
  w.takeCase(501, 500);
  CHECK(w.alarm() && w.caseHot() && !w.outside());
  w.takeCase(475, 500);
  CHECK(w.alarm());
  w.takeCase(470, 500);
  CHECK(!w.alarm());
}

static void beeping() {
  Beeper b;
  uint32_t now = 1000;
  CHECK(b.beeps(false, false, false, now) == 0);
  CHECK(b.beeps(false, false, true, now) == 2);
  CHECK(b.beeps(false, false, true, now + 30000) == 0);
  CHECK(b.beeps(false, true, true, now + 30000) == 3);  // more serious: at once
  CHECK(b.beeps(true, true, true, now + 32000) == 4);
  now += 32000;
  int times = 0;
  for (uint32_t t = 2000; t <= 60 * kMinute; t += 2000) times += b.beeps(true, false, false, now + t) > 0;
  CHECK(times >= 14 + 4 && times <= 15 + 5);
}

static void types() {
  // The MAX31856's own numbers: B 0, E 1, J 2, K 3, N 4, R 5, S 6, T 7
  const uint8_t want[] = {3, 2, 7, 4, 1, 5, 6, 0};
  for (int i = 1; i <= 8; i++) CHECK(converterType(i) == want[i - 1]);
  CHECK(converterType(0) == 3 && converterType(20) == 3);
  CHECK(tenths(-0.04f) == 0 && tenths(-195.86f) == -1959 && tenths(1371.99f) == 13720);
}

int main() {
  platinumTable();
  limitsAndDelay();
  brokenProbe();
  hotCase();
  beeping();
  types();
  if (failures) return 1;
  std::printf("Probe logic: all good\n");
}
