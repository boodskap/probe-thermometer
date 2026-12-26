// Runs the sketch itself against pretend converter chips and a buzzer. Runs on a computer: tests/run.sh
#include <cstdio>
#include <initializer_list>

#include "probe_thermometer.ino"

uint32_t fakeMs = 0;
int fakeBeeps = 0;
uint16_t fakeBatteryMv = 4000;
float fakeChipC = 28;
FakeChip fakeChip;
sensorlink::Items<sensorlink::kMaxSettings> fakeSettings;

static uint32_t poweredMs = 0, poweredSince = 0;
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == PIN_BUZZER) fakeBeeps += level == BUZZER_ON;
  if (pin == PIN_CONVERTER_SELECT) fakeChip.select(level == LOW);
  if (pin == PIN_CONVERTER_POWER) {
    if (level == LOW) poweredSince = fakeMs;
    else if (fakeChip.powered) poweredMs += fakeMs - poweredSince;
    fakeChip.power(level == LOW);
  }
}

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static int earlyReports = 0;
static bool receiverThere = true;
static sensorlink::Report last;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, fakeChipC);
  // Between readings the converter has no power, so it can't disturb the radio
  CHECK(!fakeChip.powered && !fakeChip.selected);
  reported(receiverThere);
  return last = r;
}
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(2000);
  }
}
static int32_t second(const sensorlink::Report& r) {
  int n = 0;
  for (size_t i = 0; i < r.values.count; i++) if (r.values.list[i].code == sensorlink::kTemperature && ++n == 2) return r.values.list[i].value;
  return -9999;
}

int main() {
  using namespace sensorlink;
  setup();
  CHECK(fakeBeeps == 1);

  // A thermocouple in a kiln
  fakeChip.celsius = 25.3;
  Report r = round();
  CHECK(converter.kind() == Converter::kThermocouple && fakeChip.type == 3);
  CHECK(r.values.list[0].code == kTemperature && r.values.list[0].value == 253);
  CHECK(r.values.get(kSensorFault, 9) == 0 && r.values.get(kAlarm, 9) == 0 && second(r) == 300);

  // No limits chosen: any temperature is fine, and the highest one is told
  for (double c : {600.0, 1204.5, 900.0}) {
    fakeChip.celsius = c;
    sleepMinutes(2);
  }
  r = round();
  CHECK(earlyReports == 0 && r.values.get(kTemperature, 0) == 9000 && r.values.get(kWarmest, 0) == 12045 && r.values.get(kColdest, 0) == 6000);
  sleepMinutes(2);
  r = round();
  CHECK(r.values.get(kWarmest, 0) == 9000);  // the last report arrived, so it starts afresh

  // A limit is passed
  fakeSettings.change(kProbeHighC, 1000);
  fakeChip.celsius = 1050;
  sleepMinutes(4);
  CHECK(earlyReports == 0 && fakeBeeps == 1);
  sleepMinutes(3);
  CHECK(earlyReports == 1 && fakeBeeps >= 4 && last.values.get(kAlarm, 0) == 1);

  // The probe burns through: a fault within half a minute, never a number, and the warning stays
  fakeChip.broken = true;
  sleepMinutes(2);
  CHECK(earlyReports == 2 && last.values.get(kSensorFault, 0) == 1 && last.values.get(kAlarm, 0) == 1);
  CHECK(!last.values.find(kTemperature) && !last.values.find(kWarmest) && last.values.list[0].code == kSensorFault);
  r = round();
  CHECK(!r.values.find(kTemperature));
  // A new probe
  fakeChip.broken = false;
  fakeChip.celsius = 300;
  sleepMinutes(4);
  CHECK(last.values.get(kSensorFault, 9) == 0 && last.values.get(kAlarm, 9) == 0 && last.values.get(kTemperature, 0) == 3000);

  // It breaks just before a report: that report already knows it
  fakeChip.broken = true;
  delay(200000);
  r = round();
  CHECK(r.values.get(kSensorFault, 0) == 1 && !r.values.find(kTemperature));
  fakeChip.broken = false;
  sleepMinutes(4);

  // Below zero, and another type
  fakeSettings.change(kProbeType, 3);
  fakeChip.celsius = -195.8;
  sleepMinutes(2);
  r = round();
  CHECK(fakeChip.type == 7 && r.values.get(kTemperature, 0) == -1958);

  // The unit hangs too close to the oven
  const int before = fakeBeeps;
  fakeChip.coldC = 55;
  sleepMinutes(2);
  CHECK(last.values.get(kAlarm, 0) == 1 && second(last) == 550 && fakeBeeps >= before + 4);
  fakeChip.coldC = 30;
  sleepMinutes(2);
  CHECK(last.values.get(kAlarm, 9) == 0);

  // The chip hangs, or is gone: a fault, not an old number
  fakeChip.stuck = true;
  sleepMinutes(2);
  CHECK(last.values.get(kSensorFault, 0) == 1 && !last.values.find(kTemperature));
  fakeChip.stuck = false;
  sleepMinutes(4);
  CHECK(last.values.get(kSensorFault, 9) == 0);
  fakeChip.kind = FakeChip::kMissing;
  sleepMinutes(2);
  CHECK(last.values.get(kSensorFault, 0) == 1 && !last.values.find(kTemperature) && converter.kind() == Converter::kNone);

  // The same program with a PT100 board
  fakeChip = FakeChip();
  fakeChip.kind = FakeChip::kMax31865;
  fakeChip.ohm = 68.33;  // -80 °C
  sleepMinutes(4);
  r = round();
  CHECK(converter.kind() == Converter::kPlatinum && r.values.get(kSensorFault, 9) == 0);
  CHECK(labs(r.values.get(kTemperature, 0) + 800) <= 1 && second(r) == 280);
  fakeChip.broken = true;
  sleepMinutes(2);
  CHECK(last.values.get(kSensorFault, 0) == 1 && !last.values.find(kTemperature));
  fakeChip.broken = false;
  fakeChip.ohm = 0.2;  // the two wires touch
  sleepMinutes(3);
  CHECK(last.values.get(kSensorFault, 0) == 1 && !last.values.find(kTemperature));
  fakeChip.ohm = 138.51;
  sleepMinutes(4);
  CHECK(last.values.get(kSensorFault, 9) == 0 && labs(last.values.get(kTemperature, 0) - 1000) <= 1);

  // Nobody answers: the highest value is kept for the next report, and the warning is told again
  receiverThere = false;
  fakeChip.ohm = 175.86;
  sleepMinutes(2);
  round();
  fakeChip.ohm = 119.40;
  sleepMinutes(2);
  receiverThere = true;
  r = round();
  CHECK(labs(r.values.get(kWarmest, 0) - 2000) <= 1 && labs(r.values.get(kTemperature, 0) - 500) <= 1);

  // An empty battery stops the measuring
  fakeBatteryMv = 3200;
  sleepMinutes(2);
  poweredMs = 0;
  sleepMinutes(10);
  CHECK(poweredMs == 0);
  fakeBatteryMv = 4000;
  sleepMinutes(60);
  std::printf("Converter on for %lu ms an hour\n", static_cast<unsigned long>(poweredMs));
  CHECK(poweredMs > 0 && poweredMs < 60 * 400);

  CHECK(fakeChip.wrongUse == 0);
  if (failures) return 1;
  std::printf("Sketch: all good\n");
}
