// Stands in for the shared sensor_node.h: settings, a battery, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
extern float fakeChipC;
extern sensorlink::Items<sensorlink::kMaxSettings> fakeSettings;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline float readCPUTemperature() { return fakeChipC; }
inline int32_t setting(uint8_t code) { return fakeSettings.get(code, 0); }
inline void beginNode() {
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) fakeSettings.add(i.code, i.value);
  prepareSensor();
}
inline void runNode() {}
