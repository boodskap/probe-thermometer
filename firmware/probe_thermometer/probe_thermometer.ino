// Probe thermometer: Seeed XIAO nRF52840 + Wio-SX1262 + a thermocouple or PT100 converter and a
// buzzer. It reads the probe every minute and warns by itself, by beeping and by radio. A broken
// probe is told as a fault and never as a number. Sleeping, radio, LoRaWAN and settings are in
// sensor_node.h, which every sensor product shares.
#include "sensor_node.h"  // first: it brings a millis() without jumps

#include "converter.h"
#include "probe_logic.h"

constexpr uint8_t PIN_BUZZER = D0;
constexpr uint32_t RETRY_MS = 4000;  // after a failed reading, before it is called a broken probe

Converter converter;
probe::Watch watch;
probe::Beeper beeper;
uint32_t sampledAt = 0;
bool sampledOnce = false;
bool batteryEmpty = false;
// What the report on its way says, and what the last one that arrived said
bool measuredAlarm = false, measuredFault = false;
bool toldAlarm = false, toldFault = false;
bool sentPeaks = false;

void sample() {
  probe::Limits limits;
  limits.high = setting(sensorlink::kProbeHighC) * 10;
  limits.low = setting(sensorlink::kProbeLowC) * 10;
  limits.delayMs = setting(sensorlink::kAlarmDelayMin) * probe::kMinute;
  const probe::Sample s = converter.read(setting(sensorlink::kProbeType));
  const uint32_t now = millis();
  watch.take(s, now, limits);
  watch.takeCase(s.hasCase ? s.caseTenths : probe::tenths(readCPUTemperature()), CASE_HOT_TENTHS);
  sampledAt = now;
  sampledOnce = true;
}

void beep(int times, uint32_t ms) {
  for (int i = 0; i < times; i++) {
    if (i > 0) delay(120);
    digitalWrite(PIN_BUZZER, BUZZER_ON);
    delay(ms);
    digitalWrite(PIN_BUZZER, !BUZZER_ON);
  }
}

// ---------- What sensor_node.h asks for ----------

void prepareSensor() {
  digitalWrite(PIN_BUZZER, !BUZZER_ON);
  pinMode(PIN_BUZZER, OUTPUT);
  converter.prepare();
  beep(1, 60);  // the buzzer works
}

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  if (!sampledOnce || millis() - sampledAt >= (watch.trying() ? RETRY_MS : SAMPLE_EVERY_MS)) {
    batteryEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (batteryEmpty) sampledAt = millis();  // look again later
    else sample();
  }
  if (batteryEmpty) return false;
  const int beeps = beeper.beeps(watch.caseHot(), watch.outside(), watch.fault(), millis());
  if (beeps && setting(sensorlink::kBuzzer)) beep(beeps, 150);
  return watch.alarm() != toldAlarm || watch.fault() != toldFault;
}

void measure(sensorlink::Report& report, float) {
  // Normally reportNow() has a recent reading. This is for the first round, and for a probe that
  // failed a moment ago: decide now whether it is broken.
  if (!sampledOnce || millis() - sampledAt > 2 * SAMPLE_EVERY_MS) sample();
  for (int i = 0; i < probe::kBadInARow && watch.trying(); i++) {
    delay(500);
    sample();
  }

  measuredAlarm = watch.alarm();
  measuredFault = watch.fault();
  // The receiver takes the first value as the main one, so a missing number must not let the case's
  // temperature take its place: the fault comes first then.
  if (watch.hasReading()) report.values.add(sensorlink::kTemperature, watch.temperature());
  report.values.add(sensorlink::kSensorFault, measuredFault);
  report.values.add(sensorlink::kAlarm, measuredAlarm);
  sentPeaks = watch.hasReading() && watch.hasPeaks();
  if (sentPeaks) {
    report.values.add(sensorlink::kWarmest, watch.warmest());
    report.values.add(sensorlink::kColdest, watch.coldest());
    // The case's own temperature comes second, so it only goes out together with the probe's
    report.values.add(sensorlink::kTemperature, watch.caseTemperature());
  }
}

void reported(bool delivered) {
  if (!delivered) return;
  toldAlarm = measuredAlarm;
  toldFault = measuredFault;
  if (sentPeaks) watch.forgetPeaks();
}

void setup() { beginNode(); }
void loop() { runNode(); }
