# Probe Thermometer

A battery thermometer for very hot and very cold places that you can print and build yourself. A steel probe on a cable sits in the oven, the freezer or the pipe. The unit with the battery and the radio stays outside, where it is cool. It warns when the temperature leaves your limits, and it says so when the probe breaks.

| Closed, with a probe beside it | Battery pack tipped out to charge |
|---|---|
| ![The closed unit next to a steel probe](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 84 × 105 × 24 mm. The probe's cable, which leaves at the far end, is not drawn.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

**Who it is for:** bakeries and food factories, cold stores, pharmacies and laboratories, foundries, heat treatment, potteries, brick and glass works, textile dryers, compost and biomass plants, boiler rooms, hotels and canteens.

> [!CAUTION]
> **What it must not be used for**
> - **Protecting a machine or people.** It looks once a minute, waits five minutes before it warns, and radio can fail. It can't be an emergency stop, an over-temperature cut-out or a boiler control, and it doesn't take the place of a certified fire, gas or temperature alarm.
> - **Places with explosive gas, vapor or dust.** Nothing here is made or approved for them. That includes some paint dryers, solvent ovens, flour mills and fuel stores.
> - **Live parts.** The probe's wires are joined to the electronics. Don't let the probe touch mains or bare heater wires. [More below](#choosing-and-placing-the-probe).
> - **Proof of food, medicine or product safety.** It is not calibrated or certified.

## What it does

- **Two kinds of probe.** Thermocouples (type K, and J, T, N, E, R, S or B) for heat, PT100 for cold and finer readings. Each unit carries the converter for one of the two, and the program finds out by itself which.
- **A broken probe is a fault, never a number.** The converter checks for a broken wire each time. After three failed readings the unit reports `sensor_fault`, sends no temperature and beeps. Some faults can't be seen. [Read which](#what-it-cannot-notice).
- **Warns by itself.** It beeps on its own battery, also when the receiver, the Wi-Fi or the mains is off.
- **Remembers the extremes.** Each report has the warmest and the coldest since the last one that arrived.
- **Watches itself.** If the case gets warmer than 50 °C, it warns, because its battery must stay cool.
- **Runs for a long time on one charge.** The battery pack snaps out and charges from a USB-C charger. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  P[Thermocouple or PT100] --> C[Converter] --> M[Probe thermometer]
  M --> Z[Its own beeper]
  M -- LoRa --> R[Home receiver]
  M -- LoRaWAN --> G[Gateway and network server]
  R -- Wi-Fi --> S[Boodskap]
  G --> S
```

## How it fits together

![Cutaway of the unit on a wall, with its probe reaching into an oven beside it](docs/images/cutaway.png)

![Exploded view of the unit with every printed part and board named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the version with the [circuit board](#circuit-board). You can also [wire it by hand](#wiring). The oven and the cable are drawn much smaller than they are, small details on the bought boards are simplified, and the magnetic contacts, screws and most wires are not drawn. The unit hangs on a wall that stays cool to the hand, **not on the oven itself**.

## When it warns

| What | First setting | Beeps |
|---|---|---|
| Hotter or colder than your limits | off until you choose them, then after 5 minutes outside | 3 |
| Probe broken or not connected | after 3 failed readings, a few seconds | 2 |
| The case itself above 50 °C | at once | 4 |

A warning about a limit ends when the temperature is 1 °C back inside. If the probe breaks during a warning, the warning stays on, because nobody knows that it is over.

## Choosing and placing the probe

| | Type K thermocouple | PT100 |
|---|---|---|
| Good for | Ovens, kilns, exhausts, up to what the probe is rated for | Freezers, cold stores, liquids, up to what the probe is rated for |
| The probe's own error, by its standard | Class 1: ±1.5 °C or 0.4 %. Class 2: ±2.5 °C or 0.75 %, whichever is more (IEC 60584) | Class B: ±0.3 °C at 0 °C, ±0.8 °C at 100 °C (IEC 60751) |
| Wires | 2, with plus and minus | 3 is best. 2 and 4 also work |
| Longer cable | Only thermocouple cable of the same type | Ordinary copper, all wires of the same length and thickness |

The converter adds an error of its own. We haven't measured the whole chain.

**When you buy one, ask the seller:**

- **The highest and lowest temperature of every part:** the sheath, the sleeve and the cable. The tip may be made for 1000 °C while its cable melts at 200 °C. The part of the probe that is rated for your heat has to be longer than the hot zone.
- **That the tip is electrically insulated from the steel sheath,** also called ungrounded or insulated junction. Check with a meter: neither wire may have a connection to the sheath.
- **For food: a probe that is sold for contact with food,** with papers for the country where you sell. Most cheap probes are not. Clean it as its maker says.
- **For liquids and pressure: a thermowell** fitted by someone qualified. Don't drill into a pipe, boiler or pressure vessel yourself.

**Placing it**

- The steel of the oven or machine must be earthed as usual. Keep the probe away from live heaters. Switch off and lock out the supply before you put a hand or a probe inside.
- Lead the cable away from flames, sharp edges and mains wiring, and fix it on the way, so that nobody trips over it or pulls the hot probe out.
- Tell people that the probe and its sleeve are hot.

### What it cannot notice

- **A thermocouple that is pinched or shorted somewhere along its cable** still gives a number: the temperature of that place, not of the tip.
- **A tip that has slipped out** gives the temperature where it is now. Look at the readings now and then, and set a lower limit too if a cold reading would be wrong.
- **Plus and minus swapped.** Warm the tip in your hand after fitting: the reading must rise. If it falls, swap the wires.
- **The wrong type.** With `probe_type` set to another thermocouple than yours, the numbers are plausible and wrong. Compare once with a thermometer you trust, in melting ice (0 °C) and in boiling water (100 °C at sea level).

## Parts and cost

About **₹3,300 to ₹4,000** for one unit with its probe, before delivery, wired by hand. We saw the prices on Indian shops' pages or in search results in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors. The [circuit board](#circuit-board) and its small parts replace the converter board, the buzzer board and the loose parts, and we have no price for them yet.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| **For a thermocouple:** MAX31856 converter board ([Robocraze](https://robocraze.com/products/smartelex-max31856-temperature-pcb-breakout-board-with-spi-interface), few in stock) | 390 |
| **Or for a PT100:** MAX31865 converter board **for PT100**, with a 430 Ω reference resistor ([Robocraze](https://robocraze.com/products/pt100-rtd-2-wire-temperature-sensor-breakout-board-with-max31865-amplifier-7semi), few in stock). It is sold set for 2 wires. The page says that it also takes 3 and 4 | 445 |
| **Type K probe,** steel sheath, insulated tip, with cable. We found no Indian page that states an insulated tip for a single one, so ask the seller | 500 to 1,200 (est.) |
| **Or PT100 probe,** 3 wires, 1 m, −70 to 300 °C by its page ([Robocraze](https://robocraze.com/products/pt100-rtd-3-wire-temperature-sensor-probe-1m-range-70-to-300-c-7semi)) | 470 |
| 74HC125, 14-pin. Not a 74LS125, which needs 5 V | 40 (est.) |
| SS8550 or another small PNP transistor, 3 × 100 kΩ, 4.7 kΩ, 100 nF, 1 µF ceramic | 20 (est.) |
| Active buzzer board, 3.3 to 5 V ([Robocraze](https://robocraze.com/products/active-buzzer-module)) | 25 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| M2.5 × 8 mm screws: 5 pan head (pack, cable bar), 4 countersunk (lid). 4 pan head wall screws, 4 mm thick, with plugs | 40 (est.) |
| Four M2 × 5 mm screws, only with the circuit board | 10 (est.) |
| About 90 g of PETG or ASA filament | 100 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, epoxy | 170 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

Prices and stock change. The makers' own pages for the two converter chips could not be opened from here, so their figures in this file come from search results and published libraries. Check them against the data sheets before you build a product.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board, the battery cell and your probe's cable before you print. If yours differ, change `contact_l`, `contact_w` and `cable_d` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The cable's groove is made for 4.2 mm. Wrap a thinner cable in heat-shrink tube. The pack is made for a cell of 50 × 34 × 10 mm and leaves room above it, because these cells swell a little with age. Do not press in a larger one.

Use PETG or ASA and 0.2 mm layers. Do not use PLA, because the charger gets warm and the latch bends often. The files already lie the right way up, and nothing needs supports.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | **6** | **50%** |
| `lid.stl` | 1 | 4 | 30% |
| `pack_shell.stl` | 1, and 1 for a spare pack | 4 | 30% |
| `pack_cover.stl` | 1, and 1 for a spare pack | 4 | 60% |
| `cable_bar.stl` | 1 | 4 | 100% |

[`probe_thermometer_plate.3mf`](hardware/probe_thermometer_plate.3mf) holds the parts together with these settings, and [`probe_thermometer.step`](hardware/probe_thermometer.step) is for changing them in a CAD program.

The case's settings matter. **In a computer simulation** at 40 °C, a case printed like this and held by all four wall screws carried a brief 60 N (6 kg) pull along the cable 2.8 times over, a 50 N tug on the cable away from the wall 2.1 times over, and a 20 N pull on the lid 7.7 times over. These are estimates and not physical tests. A poor print can break at about 33 N of such a tug.

> **Downloaded the case before 27 December 2026?** Download and print `case.stl` again. In the older one, two screw heads of the battery pack's cover sat on a bar in the case, so the pack could not click in.

**Print one battery pack first and try its latch,** because its release was calculated and not tried.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

This is for wiring by hand, on a small piece of perfboard. There is also a [PDF to print](docs/wiring_diagram.pdf). With the [circuit board](#circuit-board) you don't need it.

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| 74HC125 pin 14, pin 7 | 3V3, GND, and 100 nF between the two pins |
| D8 | 74HC125 pin 2. Pin 3 goes to the converter's SCK |
| D10 | 74HC125 pin 5. Pin 6 goes to the converter's SDI |
| D6 | 74HC125 pin 9 **and pin 13**. Pin 8 goes to the converter's CS |
| Converter's SDO | 74HC125 pin 12. Pin 11 goes to D9 |
| D7 | 74HC125 pins 1, 4 and 10, and through 4.7 kΩ to the transistor's base |
| Transistor's emitter, collector | 3V3, converter's VIN (or 3V3, if it has no VIN) |
| 1 µF | Between the converter's VIN and GND |
| 100 kΩ, three times | D6 to 3V3, D7 to 3V3, converter's SDO to GND |
| Buzzer board VCC, GND, I/O | 3V3, GND, D0 |

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you join the two boards.** By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. That button would sound the buzzer, and would short the pin while the program holds it high.
>
> 1. D0 is the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board. If the strip isn't soldered yet, pull that one pin out of it instead.
> 2. Join the boards. With no battery, no USB and nothing else on D0, measure between D0 and 3V3 on the XIAO. If the meter shows about 10 kΩ, the pin still touches.
> 3. Only then solder the D0 wire to the XIAO itself.

The radio board uses D1 to D5 and D8 to D10. The converter shares D8, D9 and D10 with it on purpose, and nothing else may be joined to them. The BAT pads are under the XIAO: solder that lead before the radio board covers them. Transistors with the same name can have their three legs in another order, so check yours with a meter.

**The gates and the transistor are needed.** A MAX31865 takes more than 1 mA even while it rests, which would empty the battery within two months. So the converter has power for only a third of a second in each minute. Without power, a chip pulls on the lines that it shares with the radio, so the 74HC125 cuts them off.

**Connecting the probe**

- **Thermocouple:** two wires, plus and minus. In the IEC colors type K is green for plus and white for minus. In the American colors it is yellow for plus and **red for minus**.
- **PT100 with 3 wires:** find the two wires with almost no resistance between them (0 to 2 Ω). Between either of them and the third you measure about 110 Ω at room temperature. The pair goes to F+ and RTD+, and the third to RTD−, which has to be joined to F−. Set the bridges on the converter board to 3 wires as its maker describes.
- **PT100 with 2 wires:** one wire to F+ and RTD+ joined, the other to RTD− and F− joined. The cable's own resistance then adds about 2.6 °C for each ohm.

## Circuit board

The pictures of the board are [at the top of this page](#probe-thermometer).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures show the version for a thermocouple, and the radio boards in them are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/probe_thermometer_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**Two versions of one board. Never fit both converters.**

| Version | What is fitted | Parts list |
|---|---|---|
| Thermocouple | U4 (MAX31856), J2, R8, R9, C5 to C9 | [`probe_thermometer_parts_list.csv`](hardware/pcb/fabrication/probe_thermometer_parts_list.csv) |
| PT100 | U5 (MAX31865), J3, R10, C10 to C12 | [`probe_thermometer_parts_list_pt100.csv`](hardware/pcb/fabrication/probe_thermometer_parts_list_pt100.csv) |

The placement file is for the thermocouple version. For the PT100 version, let the maker fit the common parts and solder the others by hand, or change the "do not fit" marks in the KiCad project and export it again.

**Differences from the hand wiring.** The converter and the buzzer sit on the board, so you don't need the bought boards for them. A transistor protects the XIAO against a reversed battery. Four single gates (74LVC1G125) do the work of the 74HC125. The XIAO and the LoRa board lie side by side, and D0 isn't joined to the LoRa board, so **the D0 pin stays whole**.

**Ordering.** Everything is in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the Gerber files, parts lists, placement file, schematic and assembly drawing. Order 2 layers, 1.6 mm, with a lead-free finish. The shop's part numbers are left empty, because we could not check them. Look at the maker's preview for each part's direction. Measure your radio kit first: the height of its sockets and pins is our estimate. Also compare the pins of your buzzer, your screw terminal and the SS8550 with the parts list. The converter chips have pins only 0.65 mm apart, so let the board maker solder them.

| Socket | What plugs in |
|---|---|
| J1, JST PH, 2 pins | The lead from the case's battery contacts. The board shows + and − |
| J2, 2-pole screw terminal | Thermocouple: + and − are printed on the board |
| J3, 3-pole screw terminal | PT100: the pair to A and A, the third wire to B. With 2 wires, join A and A with a bit of wire. With 4 wires, leave one of the second pair out |

**Putting it together.** These steps replace steps 3 and 4 [below](#putting-it-together).

1. Solder the small parts, or have the board maker do it. Then solder the sockets and the buzzer.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus. Check that they touch nothing else, solder the 14 pins and the two wires, and cut them short.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Cut all soldered pins under the board to 2 mm or less.
5. Before any power, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it from USB only, with the probe not connected, and load the program. Then take USB off.
7. Screw the board onto the four posts in the case with **M2 × 5 mm screws**. Longer ones can come through the floor.
8. Check plus and minus of the battery lead with a meter, and only then plug it into J1. If its plug has the wires the other way round, change them **one at a time**, with the battery pack out.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/probe_thermometer`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

It should beep once when it starts. If it beeps all the time instead, your buzzer board works the other way round: change `BUZZER_ON` in `config.h` to `HIGH`.

## Putting it together

First load the firmware and try everything on the table.

![Inside of the case with the circuit board: cable bar at the end wall, then the probe terminal, converter, buzzer, XIAO and LoRa board](docs/images/inside.png)

The steps are for hand wiring. With the [circuit board](#circuit-board), its own steps replace steps 3 and 4.

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Bring the probe's cable in through the hole in the end wall. Lay it in the groove and screw the cable bar down on it, until it can't be pulled through.
3. Cut the D0 pin and check it as described under [Wiring](#wiring). Solder everything as in the wiring diagram and insulate every joint. Lay the boards on foam tape, level with the four posts, with the buzzer under the slots in the lid. Keep the wall screw holes free.
4. Keep the antenna flat along a side wall, away from the probe's cable and from steel.
5. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. **Solder the charger board and the contacts first, and the cell last.** Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. Hold the cell with one strip of thin foam tape, so that it has room to swell a little.
6. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.
7. Screw the case to a wall with **all four** screws: two beside the board, two under the pack. Choose a dry indoor place where the wall stays below 40 °C, out of the way of hot air when the oven door opens.
8. Screw on the lid. Put the pack's two tabs into the slots, and press the other end down until it clicks. The unit beeps once.
9. Warm the probe's tip in your hand: the reading must rise. Then pull one probe wire out of its terminal: within a minute or so it must beep twice and report a fault. Put it back.
10. Put the probe in its place, with the oven or machine cold and switched off.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The thermometer has its own card there. An older receiver doesn't know this product's settings, so load the newest version.
2. Set `probe_type` if your thermocouple isn't type K.
3. **Set your limits.** Until then, it gives no warning about the temperature.

It reports every 15 minutes, and at once when a warning or a fault starts or ends:

| Name | Meaning |
|---|---|
| `temperature_c` | the probe. Missing while the probe has a fault |
| `sensor_fault` | the probe is broken, not connected or can't be read |
| `alarm` | outside your limits, or the case is too hot |
| `warmest_c`, `coldest_c` | since the last report that arrived |
| `temperature_2_c` | the case |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 900 | Time between reports |
| `probe_type` | 1 | Thermocouple: 1 K, 2 J, 3 T, 4 N, 5 E, 6 R, 7 S, 8 B. A unit with a PT100 ignores it |
| `probe_high_c` | 1800 | Warns above this. The first value means no warning |
| `probe_low_c` | −270 | Warns below this. The first value means no warning |
| `alarm_delay_min` | 5 | How long outside a limit before it warns |
| `buzzer` | 1 | 0 for no beeps |

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the thermometer again.

> [!WARNING]
> **Take the probe's wires off before you connect USB.** The probe is not isolated from the USB socket. On a machine with a fault, its voltage could reach your computer and you.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"probe_high_c": 250}`. `{"link": "receiver"}` goes back to the home receiver.

A gateway with mains power is off in a power cut too. The thermometer beeps all the same.

## Battery

**Expected life: ten months to a year on one charge.** This is a calculation and not a measurement. It takes about 4 to 5 mAh a day, part of it the cell's own loss, from about 1500 usable mAh, with a reading every minute and a report every 15 minutes. Long warnings, a weak radio link and a warm place shorten it.

There is no solar panel, because the unit hangs indoors. To charge:

1. Press the button at the pack's end toward the pack, and lift that end out. The probe stays where it is.
2. **Take the pack away from the oven** to a cool place, and plug a USB-C cable and charger into it. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks.

The thermometer does not watch anything while the pack is out. A second pack avoids that gap. The receiver says when the battery is low. The light on the charger board shows that the pack is charging.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Never leave the pack or the unit in the sun, on an oven or in a freezer. If the unit says that its case is too hot, move it.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell, and stop using a pack whose cover no longer sits flat.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **You have to hear it.** The beeper is small. Messages need the receiver, its power and your internet.
- **Slow by design.** A probe itself needs seconds to minutes to follow a change, the unit looks once a minute, and it waits `alarm_delay_min` before it warns.
- **The case is for dry indoor places.** It isn't waterproof. Don't hose it down.
- **Electrical noise.** Large motors, induction heaters and ignition sparks can disturb a thermocouple's tiny voltage. The program throws away readings that the converter marks as bad, but not every disturbed one.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules. Selling these units would need equipment type approval.

## Packaging

![The open box from above, with the probe thermometer and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 260 x 235 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This is a proof of concept. A company that takes it further should at least do this:

**Test what is only calculated**
- Print it, wire it and compare it with a calibrated thermometer over the whole range, with thermocouples and with PT100.
- Break, short and swap every probe wire, and check what it reports.
- Pull on the cable and the case with a scale, after weeks at 45 °C.
- Measure the battery life, the radio's range, and the readings next to a large motor and an induction heater.
- Measure how warm the case gets on a real wall beside an oven, a kiln and a boiler.

**Improve**
- Isolate the probe input from the battery and USB, so that a fault in the machine can't reach a person or a computer.
- Make one circuit board with its own certified radio module, and surge protection for long cables.
- Use a panel socket for the probe (a miniature thermocouple socket or an M12 plug), so that a cleaner or cook can change it.
- Add calibration values for each probe, and a reminder to calibrate again.
- Make a sealed case that can be hosed down for food factories, and one for more than one probe.
- Add signed updates by radio.

**Ask a test lab about**
- Thermocouples and PT100: IEC 60584 and IEC 60751. For food and cold chains, EN 12830 and EN 13485, and traceable calibration.
- Materials in contact with food: the rules of FSSAI in India, and of every other country of sale.
- Electrical safety of the unit, such as IEC 61010-1, and electromagnetic compatibility.
- The lithium cell: IEC 62133-2, with BIS registration in India, and UN 38.3 for transport.
- Equipment type approval of the radio by India's WPC, and the rules of every other country of sale.

This list comes from general knowledge of such products. It is a start for that talk, and not a statement of which rules apply.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/probe_thermometer`](firmware/probe_thermometer) | The program. `probe_logic.h` decides, `converter.h` reads the two converter chips. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The 3D models of the board's standard parts come from KiCad's library (CC BY-SA 4.0 with an exception for designs). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
