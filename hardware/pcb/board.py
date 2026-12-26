"""Probe thermometer board for the indoor case with a 60 mm bay. x and y are the case's own (as in case.part.txt).

One converter is fitted, never both: U4 (MAX31856) with its parts for a thermocouple, or U5 (MAX31865) with its
parts for a PT100. They share the radio's SPI lines through four gates, because a converter without power would
pull those lines down."""
from boardkit import Board, run
b = Board("probe_thermometer", "Probe thermometer board", date="2026-12-26",
          # The corner is left out for the battery pack's wires. The wall screws lie beyond x = -30 and 30
          outline=[(-29.6, 44.4), (-25.2, 44.4), (-25.2, 41.7, .5), (29.6, 41.7), (29.6, 89.7), (-29.6, 89.7)],
          radius=0.6, holes=[(26.5, 43.9, 2.2), (-21.0, 43.9, 2.2), (26.5, 87.2, 2.2), (-27.0, 87.2, 2.2)],
          texts=[("A", 2.0, 80.6, {"size": 0.8}), ("A", 5.5, 80.6, {"size": 0.8}), ("B", 9.0, 80.6, {"size": 0.8}), ("LIPO", -25.4, 55.2, {"size": 0.9})],
          notes=["Pins as in probe_thermometer.ino: D0 buzzer (LOW = on), D6 converter select (LOW = on), D7 converter power (LOW = on).",
                 "Fit EITHER U4, R8, R9, C5 to C9 (thermocouple) OR U5, R10, C10 to C12 (PT100). Never both.",
                 "The probe input is not isolated from the battery and USB. Use a probe whose junction is insulated from its sheath."])
b.core(xiao=(1.4, 57.0), wio=(20.0, 57.0), rot=0, d0="BUZZER", d6="PROBE_CS", d7="PROBE_ON")
b.battery(plug=(-26.4, 50.4), fet=(16.5, 64.2), res=(21.3, 64.2))
b.radio_caps(c10u=(16.5, 60.4), c100n=(21.3, 60.4))

B = "Converter power, on only while it measures"
b.pnp_switch(3, "PROBE_ON", "VPROBE", q=(20.4, 77.6), rb=(25.6, 77.6), rp=(25.6, 74.6), block=B, base="4.7k")
b.cap("C3", "1uF", {1: "VPROBE", 2: "GND"}, (20.4, 73.6), 0, "0805", "X7R 10 V", B)

B = "Gates between the radio's lines and the converter"
def gate(ref, oe, a, y, at, rot=0):
    b.add(ref, "74xGxx:SN74LVC1G125DBV", "Package_TO_SOT_SMD:SOT-23-5", "74LVC1G125", {1: oe, 2: a, 3: "GND", 4: y, 5: "+3V3"}, at, rot,
          "SN74LVC1G125DBV", "Single gate with switch-off, SOT-23-5", B)
gate("U3", "PROBE_ON", "LORA_SCK", "P_SCK", (16.1, 56.2))
gate("U6", "PROBE_ON", "LORA_MOSI", "P_MOSI", (21.6, 56.2))
gate("U7", "PROBE_ON", "PROBE_CS", "P_CS", (-20.6, 64.6))
gate("U8", "PROBE_CS", "P_MISO", "LORA_MISO", (19.0, 51.0))
b.cap("C4", "100nF", {1: "+3V3", 2: "GND"}, (24.6, 51.4), 90, block=B)
b.res("R12", "100k", {1: "+3V3", 2: "PROBE_CS"}, (-25.0, 64.6), 90, block=B)
b.res("R13", "100k", {1: "P_MISO", 2: "GND"}, (-3.6, 72.4), 90, block=B)

B = "Thermocouple converter"
b.add("J2", "Connector:Screw_Terminal_01x02", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-2-3.5-H_1x02_P3.50mm_Horizontal", "TYPE K", {1: "TC_P", 2: "TC_N"}, (-13.2, 84.4), 180,
      "Phoenix Contact PT 1,5/2-3,5-H", "Screw terminal, 2 poles, 3.5 mm", B, {1: "+", 2: "-"})
b.res("R8", "100R", {1: "TC_N", 2: "TC_NF"}, (-17.2, 79.4), 0, block=B)
b.res("R9", "100R", {1: "TC_PF", 2: "TC_P"}, (-12.8, 79.4), 0, block=B)
b.cap("C5", "100nF", {1: "TC_PF", 2: "TC_NF"}, (-20.4, 74.5), 90, block=B)
b.cap("C6", "10nF", {1: "TC_PF", 2: "GND"}, (-23.0, 74.5), 90, block=B)
b.cap("C7", "10nF", {1: "TC_NF", 2: "GND"}, (-25.6, 74.5), 90, block=B)
b.add("U4", "boodskap:MAX31856", "Package_SO:TSSOP-14_4.4x5mm_P0.65mm", "MAX31856", {1: "GND", 2: "TC_NF", 3: "TC_NF", 4: "TC_PF", 5: "VPROBE", 6: None, 7: None,
      8: "VPROBE", 9: "P_CS", 10: "P_SCK", 11: "P_MISO", 12: "P_MOSI", 13: None, 14: "GND"}, (-15.0, 74.5), 270, "MAX31856MUD+", "Thermocouple converter, TSSOP-14", B)
b.cap("C8", "100nF", {1: "VPROBE", 2: "GND"}, (-9.8, 74.5), 90, block=B)
b.cap("C9", "100nF", {1: "VPROBE", 2: "GND"}, (-7.2, 74.5), 90, block=B)

B = "PT100 converter: fit these in place of the thermocouple's parts"
D = dict(dnp=True)
b.add("J3", "Connector:Screw_Terminal_01x03", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-3-3.5-H_1x03_P3.50mm_Horizontal", "PT100", {1: "RTD_N", 2: "RTD_P", 3: "FORCE_P"}, (9.0, 84.4), 180,
      "Phoenix Contact PT 1,5/3-3,5-H", "Screw terminal, 3 poles, 3.5 mm", B, **D)
b.add("U5", "Sensor_Temperature:MAX31865xAP", "Package_SO:SSOP-20_5.3x7.2mm_P0.65mm", "MAX31865", {1: None, 2: "VPROBE", 3: "VPROBE", 4: "RREF_H", 5: "RREF_H", 6: "RREF_L", 7: "RREF_L",
      8: "FORCE_P", 9: "FORCE_P", 10: "RTD_P", 11: "RTD_N", 12: "RTD_N", 13: "GND", 14: "P_MOSI", 15: "P_SCK", 16: "P_CS", 17: "P_MISO", 18: "GND", 19: "GND", 20: None},
      (6.0, 74.5), 270, "MAX31865AAP+", "PT100 converter, SSOP-20", B, **D)
b.add("R10", "Device:R", "Resistor_SMD:R_0805_2012Metric", "430R 0.1%", {1: "RREF_L", 2: "RREF_H"}, (13.6, 78.6), 0, "430R 0.1% 25 ppm 0805", "Reference resistor 430, 0.1%, 25 ppm, 0805", B, **D)
b.cap("C10", "100nF", {1: "RTD_P", 2: "RTD_N"}, (-0.6, 77.0), 90, block=B, **D)
b.cap("C11", "100nF", {1: "VPROBE", 2: "GND"}, (13.6, 75.4), 0, block=B, **D)
b.cap("C12", "100nF", {1: "VPROBE", 2: "GND"}, (13.6, 72.4), 0, block=B, **D)

B = "Buzzer"
b.pnp_switch(2, "BUZZER", "BUZZ+", q=(-10.6, 60.6), rb=(-0.9, 51.0), rp=(3.7, 51.0), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-18.0, 51.5), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (-13.4, 43.8), 0, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
b.fed = ["VPROBE"]
run(b)
