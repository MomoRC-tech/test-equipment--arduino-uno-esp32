<a id="top"></a>

# 🔧 Hardware

🏠 [Overview](../README.md) › 🔧 Hardware › **Hardware**

What is inside the box, which controller owns which function, and how the PC finds each device.

> [!NOTE]
> **Status:** architecture and housing layout approved. See [open items](open-items.md) for measurements and bench checks.

---

<a id="architecture"></a>

## 1. 🧩 Architecture

> [!TIP]
> **Selected:** one USB cable connects the PC directly to the housed Uno and powers the box. No USB hub. The USB–RS-232 adapter for port 2 and the Bluetooth stick stay outside the housing and plug directly into separate PC ports.

| Function | Owner | Why |
| --- | --- | --- |
| RS-232 port 1 | Uno: AltSoftSerial (TX D9, RX D8) + MAX3232 at 5 V | Precise, scripted timing. Proven feed (19,200 8N1, zero errors in a 1-hour run with port 2 alongside) |
| RS-232 port 2 | Standalone USB–RS-232 adapter outside the housing, on its own PC port, pyserial | Hardware UART with handshake lines, no extra parts. USB latency, so no precise timing |
| Relay 1 | Uno D7 | 5 V logic, stable firmware |
| Relay 2 (later) | Uno D5, reserved | Housing keeps room for a second 26 × 50 mm module; its jacks go on a spare-opening plate |
| Bluetooth (Classic + BLE) | USB Bluetooth stick in a PC port, outside the box | No firmware. The PC acts as the client, like a phone app: BLE through `bleak`, Classic SPP as a Windows COM port |
| Wi-Fi | The PC's own Wi-Fi adapters, outside the box | Already present |
| Expansion | [GPIO pins](manual.md#protocol) on the Uno header | Lift the header insert to connect leads |

> [!TIP]
> **Selected:** TP-Link UB600 Bluetooth 6.0 Nano USB adapter (Classic + BLE; driver from Windows Update or [TP-Link](https://www.tp-link.com/en/support/download/ub600/)). Ordered. Wi-Fi tests keep the PC's separate TP-Link Nano adapter, so Bluetooth and Wi-Fi never share one radio.

On arrival:

- [ ] Note the hardware version and hardware ID (Device Manager › Properties › Details › Hardware IDs) here.
- [ ] Check a BLE scan with `bleak` and one Bluetooth Classic SPP connection through its COM port.

Windows runs one Bluetooth adapter at a time: the stick is the PC's Bluetooth. An ESP32 for device emulation or precise fault injection is an [optional later addition](open-items.md#hardware).

Only one UART on the Uno: the hardware UART belongs to USB, and SoftwareSerial next to AltSoftSerial corrupts reception. AltSoftSerial also takes D10's PWM, so D10 stays a plain GPIO.

<a id="schematic"></a>

### Wiring schematic

[![MoBench-Uno wiring schematic](images/mobench-uno-wiring.svg)](images/mobench-uno-wiring.svg)

Open the [editable KiCad project](../electronics/schematic/mobench-uno.kicad_pro). This hardware guide owns the connections. See the [load monitor wiring](#load-monitor) for the external supply, load and return connections.

| Uno | Hailege MAX3232 pad | Port 1 (male DE-9) |
| --- | --- | --- |
| D9 TX | R2 TTL in → L4 RS-232 out | 3 TX |
| D8 RX | R1 TTL out ← L3 RS-232 in | 2 RX |
| 5V | R3 supply; leave L2 unwired | — |
| GND | R4 ground; L1 is common with R4 on the board | 5 GND via L1 |

Use the [Hailege H-1-0290 pad map](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/modules.md#rs232-module) to identify pad functions before soldering.

<a id="relays"></a>

### 1.1 Relay module

> [!TIP]
> **Selected:** the owner's 1-channel 5 V relay module (red PCB, "1 Relay Module high/low level trigger"), jumper set to **H** (high-level trigger), so it matches the sketch default (D7 active HIGH).

Connect Uno 5V to module VCC, Uno GND to module GND, and Uno D7 to module IN.

| Property | Value |
| --- | --- |
| PCB | 26 × 50 mm, four corner mounting holes |
| Relay | JQC-3FF-S-Z, 5 V DC coil, changeover contact (COM, NO, NC on a 3-way screw terminal) |
| Contact rating (relay print) | 10 A 30 V DC, 10 A 250 V AC |
| Coil current | ~72 mA (0.36 W coil, typical datasheet value) |
| Input side | 3-way screw terminal (supply, ground, IN), optocoupler, driver transistor, flyback diode, LEDs for power and relay state |

Relay 1 uses two female 4 mm jacks for **supply + in** and **load + out**. See the [load monitor wiring](#load-monitor) for the path through the relay and the external supply return. The load stays powered while the relay rests and is cut while it is energised. NO stays inside the box.

In H mode a floating IN leaves the relay off, so it stays off while the Uno boots or is unplugged. Check this once on the bench.

<a id="load-monitor"></a>

### 1.2 External load monitor

> [!TIP]
> **Selected:** Hailege INA219 I²C module as supplied, using a shared ground. Use it when the lab supply's negative terminal can share Uno USB/PC ground and the monitor reference is the only bond between those grounds.

| Connection | Wiring |
| --- | --- |
| Load positive | Lab supply `+` → inline fuse at the supply → box `+` input jack → `VIN+` on the INA219 → shunt → `VIN−` → relay `COM` → `NC` → box `+` output jack → load `+` |
| Load return | Load `−` → lab supply `−` on a dedicated wire |
| Voltage reference | INA219/Uno `GND` → lab supply `−` at the supply terminal |
| Uno I²C and power | Uno `SDA` → INA219 `SDA`, Uno `SCL` → INA219 `SCL`, Uno `5V` → INA219 `VCC`, Uno `GND` → INA219 `GND` |

Use the Uno R3 header pins marked `SDA` and `SCL` next to `AREF`. The board connects these to A4 and A5 respectively, so the analog header exposes the same two signals. [Arduino Uno R3 pinout](https://content.arduino.cc/assets/A000066-full-pinout.pdf)

The INA219 at I²C address 0x40 senses bus voltage at VIN− relative to ground. VIN− is ahead of the relay, so it stays near the input voltage during a cut. The measured current drops to about 0 mA.

| State | 2026-12-07 self-test (12 V supply, Becker bridge as load) |
| --- | --- |
| Relay off | 12.0 V, 83–86 mA |
| Relay on (load cut) | 12.0 V, 0.2 mA |

When the load must stay isolated or another ground connection is present, leave the MoBench jack path disconnected and read current at the supply.

The listing photo shows an `R100` shunt and four mounting holes. The [TI INA219 datasheet](https://www.ti.com/lit/ds/symlink/ina219.pdf#page=5) limits the IC inputs to 26 V and specifies a maximum shunt measurement range of ±320 mV. With a nominal 0.1 Ω shunt, that corresponds to ±3.2 A full scale and about 1.02 W in the shunt at full scale. The monitored jack path has a ceiling of **26 V DC / 3 A**. Set the supply below 26 V with enough margin to keep the INA219 inputs below 26 V during switching. Limit current to the verified module and wiring capacity, up to 3 A. Continuous operation at 3 A is [pending validation](open-items.md#hardware).

<a id="esp32-boot"></a>

<a id="esp32-reset"></a>

### 1.3 ESP32 reset and optional BOOT leads

| Connection | Wiring |
| --- | --- |
| Reset | Uno D4 → fitted 1 kΩ series resistor → ESP32 EN (CHIP_PU) |
| BOOT (optional) | Uno D3 → separate 1 kΩ series resistor → ESP32 IO0 (GPIO0) on the original Becker bridge |
| Reference | Uno and ESP32 share ground through their USB connections to the same PC |

Identify EN and the BOOT pin from the ESP32 board’s pinout. On the original Becker bridge, look at the component side with Micro-USB at the bottom. IO0 is J3-14, the sixth pin up on the right header. Connect the temporary leads while both boards are off. Confirm Uno firmware **0.2.1 or later** with `INFO` before connecting D3. [Becker bridge pinout](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/modules.md#esp32-pinout)

> [!WARNING]
> The Uno uses 5 V logic. ESP32 EN and IO0 use 3.3 V. Use only a low output or a high-impedance input on the Uno pins connected to them. Each 1 kΩ resistor limits current during contention. The firmware guard rejects commands to drive high or enable the Uno’s 5 V pull-up.

The 2026-12-07 temporary self-test read EN high → low → high on hold and release. The owner also confirmed that the Becker bridge restarted via D4 → EN and its uptime reset. In the automatic release test, EN was released about 15.4 s after D4 went low, with no release command sent.

Disconnect the temporary leads before [standalone USB flashing](manual.md#esp32-flash) or returning the ESP32 to service. See [Uno reset and BOOT commands](manual.md#esp32-reset).

---

<a id="usb"></a>

## 2. 🔌 USB connections and device identification

| Device | PC port | Powers |
| --- | --- | --- |
| Housing: Uno USB (A–B cable) | A fixed, labelled PC port | Uno, MAX3232, relays |
| Port-2 adapter (standalone, captive 1 m lead) | A second fixed, labelled PC port | Adapter |
| Bluetooth stick | Plugged straight into a PC port | Stick |

- Estimated draw on the Uno cable (typical datasheet figures, not measured): Uno ~50 mA, MAX3232 a few mA, each relay ~70 mA while switched. About 0.13 A with one relay, 0.2 A with both. Any USB 2 port (500 mA) is enough. Relays rest de-energised (load on NC).
- Identify each device before passing its assigned COM port to a tool.

| Device | Identified by |
| --- | --- |
| Uno | ID command (`UNO/1` → `UNO/1 READY`) |
| Bluetooth stick | The Windows Bluetooth adapter (the only one on the PC); no COM port |
| Adapter | Fixed PC port: its USB location path. The tool never probes it, since probe bytes would reach the RS-232 line |
| ESP32 under test | Its USB bridge's VID/PID and serial number, or compare the port list before and after plugging it in |

> [!TIP]
> **Selected:** port 2 is the owner's existing Akyga AK-CO-02 USB–RS-232 cable (CH340, `1A86:7523`, no serial number, 1 m, male DE-9 with thumbscrews), unmodified.

The Uno and the adapter share VID:PID `1A86:7523` and have no USB serial number, so VID/PID alone cannot tell them apart.

---

<a id="housing"></a>

## 3. 📦 Housing outline

> [!TIP]
> **Selected:** PETG base with four full-height walls and a flat, removable lid. Estimated outside size is 135 × 100 × 50 mm (X × Y × Z). All connectors stay with the base.

| Position in top view | Layout |
| --- | --- |
| Rear (+Y) | The single PC cable plugs directly into the Uno's USB-B socket through the rear cutout. The wall covers the Uno's barrel jack and includes spare opening 2 |
| Front (−Y) | Male DE-9 for RS-232 port 1, with hex posts and PC pinout (TX pin 3, RX pin 2, GND pin 5). Relay 1 jack positions **COM** (supply + in) and **NC** (load + out). Retain the original **max. 30 V DC / 5 A** engraving. For use, follow the [monitored jack limits](#load-monitor). Use at least 0.75 mm² internal relay wiring |
| Right (+X) | Spare opening 1 for a future relay 2 jack plate |
| Left (−X) | Low ventilation slots |
| Inside | Uno with hot-glued MAX3232 at the rear left, USB edge against the rear wall. Relay 1 sits in the middle-right. A matching relay 2 footprint sits to its right. Both relay footprints run 50 mm along Y |

| Feature | Construction |
| --- | --- |
| Base and lid | R6 vertical corners, R3 lid edges and paired slots in the lid. Four M3 screws into corner-post heat-set inserts. Engrave `MoBench-Uno` and the MomoRC emblem on the lid, and engrave the port labels. Follow the [Becker bridge design rules](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md#rules) for the styling, with 0.6 mm engraving depth and letters about 2–4 mm high |
| Uno header access | A flush, screw-free insert rests on a recessed ledge in the main lid. Lift it by the front finger notch for access to the digital, analog, power and ICSP headers. Set the insert aside while connecting leads |
| Port 1 mount | Install from the front with a flush flange recess, D-shaped through-cutout and interior nut stops, following the [Becker bridge front mount](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md#rules). See [part sizes](#part-sizes) for the connector dimensions |
| Spare openings | Each opening is 50 × 25 mm clear. The same 3 mm blanking plate slides into internal guides from above, rests on printed stops and is held down by the installed lid. Lift it by the top notch with the lid off. A custom connector plate can use the same guide profile |

Continue edits in the Fusion master **Momos Projects › Elektronik › MoBench-Uno**. The [parametric Fusion 360 archive](../cad/MoBench-Uno.f3d) has separate components for the base, lid, interchangeable blanking plate and Uno header insert. Shared parameters set the lid screw pattern, spare opening guides and header insert fit.

<a id="part-sizes"></a>

### 3.1 Part sizes for the housing

| Part | Size | Source |
| --- | --- | --- |
| Arduino Uno clone (CH340G) | Board 68.6 × 53.4 mm; USB-B and barrel jack on one short edge | [Arduino UNO R3 CAD](https://docs.arduino.cc/hardware/uno-rev3/) and [Xem Studio board STEP](https://www.xemstudio.com/objects/arduino-uno-r3/) used as the envelope reference |
| Hailege MAX3232 board | Hot-glued onto the Uno; stays inside the Uno's outline | Owner |
| Hailege INA219 board | Estimated 25.4 × 22.2 mm, four Ø2.5 mm holes | Listing photo compared with the [original Adafruit layout](https://github.com/adafruit/Adafruit-INA219-Current-Sensor-PCB/blob/master/Adafruit_INA219_CurPowerMonitor.brd) |
| Relay module (each) | PCB 26 × 50 mm, four corner holes; relay body 15 mm above the PCB | Owner measurement |
| DE-9 panel connector (port 1) | Same panel connector as the Becker bridge: flange 31 × 12.6 × 1.0 mm, holes Ø3.1 mm at 25.0 mm; rear body 19.3 × 10.9 × 5.0 mm (8.0 mm with solder cups) | [Bridge housing](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md) |
| 4 mm lab jacks | M6 thread | Owner |
| Heat-set inserts | ruthex RX-M3x5.7 (Ø4.6 × 5.7 mm): bore Ø4.0 mm, at least 6.7 mm deep, at least 2.0 mm material around | Same inserts and printed-bore fit test as the [Becker bridge](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md) |

> [!WARNING]
> The original engraving predates the INA219. Use a fused DC supply within the [monitored jack limits](#load-monitor). Size the fuse for the verified current limit, up to 3 A. Never connect mains voltage.

<a id="printing"></a>

### 3.2 Print and fit

| Part | 3MF | STL | Print orientation |
| --- | --- | --- | --- |
| Base | [3MF](../cad/mobench-base.3mf) | [STL](../cad/mobench-base.stl) | Floor down, opening up |
| Lid | [3MF](../cad/mobench-lid.3mf) | [STL](../cad/mobench-lid.stl) | Underside down, engraving up |
| Header insert | [3MF](../cad/mobench-header-insert.3mf) | [STL](../cad/mobench-header-insert.stl) | Flat |
| Blanking plate ×2 | [3MF](../cad/mobench-blanking-plate.3mf) | [STL](../cad/mobench-blanking-plate.stl) | Flat, with the 57 × 36.65 mm face on the bed |

| Interface | CAD dimensions in mm |
| --- | --- |
| Enclosure | 135 × 100 × 50 assembled. Floor 2.5, walls 3, lid 4 |
| Lid fixation | Ø3.4 M3 clearance holes, Ø4.0 × 7 blind insert bores |
| Uno header insert | 55 × 54 clear opening, aligned over the Uno R3 header layout. Insert 57.4 × 56.4 × 2, with a 1.5-wide seating ledge, 0.30 clearance per side and a Ø14 finger notch |
| Spare plates | 57 × 36.65 × 3. Guide clearance 0.30 per edge and 0.25 per face. The installed lid leaves 0.35 vertical clearance at the top stop |
| DE-9 | 31.6 × 13.2 × 1.0 flange recess, tapered opening 19.9 × 11.5 at its widest, Ø3.1 mounting holes at 25.0 pitch. The two interior nut stops have 45° ramps on their undersides |
| USB-B | Provisional 15 × 13 cutout positioned from the [Arduino R3 footprint](#part-sizes) |
| COM and NC | Ø6.4 bores at 19 centres. Clearance estimates use a Ø13 head and Ø12 nut across corners |
| PCB seats | 6 above the floor, with blind screw pilots. Relay mounting pattern estimated at 20 × 44. Uno/MAX3232 assembly height estimated at 25 from pin tips to top |
| INA219 mount | Four Ø5.2 bosses, 4 above the floor behind the relay footprints, with Ø1.7 blind pilots for M2 screws. Estimated hole pitch 20.32 × 17.16. An assumed 1.6 mm PCB leaves 0.9 mm below the rear blanking plate |

Start with PETG on the P1S, 0.4 mm nozzle and 0.20 mm layers. Both spare apertures have a 50 mm unsupported top span when printed floor down. For a first check, print one upright PETG wall coupon with a 50 × 25 mm rectangular opening in a 65 × 46 × 3 mm wall and a 10 mm-deep foot. Match the opening's 12 mm lower edge and use the same filament, cooling and bridge settings. Check the bridge underside against a straight edge and the clear aperture with calipers. If the bridge sags into the opening, add removable support beneath that span.

Fusion checked the blanking plate slide paths, the lift-out insert and the clear opening over the Uno R3 header locations. The STL and 3MF meshes are closed. Bambu Studio sliced the parts in the listed orientations using P1S PETG HF settings. At each DE-9 nut stop, the outer wall steps inward by at most 0.20 mm per layer. The DE-9 stops receive no automatic support. Automatic tree supports reach the rear and right spare openings (50 mm each), the rear USB-B opening (15 mm) and the left intake slots (5 mm each). Bridge quality at these openings still needs a print check. If printing the first base before checking the bridges, enable automatic tree supports and clear the openings before fitting the connectors and plates. See [open items](open-items.md#hardware) for physical checks.

The first yellow PLA prototype stopped before the walls printed. For the revised base, Bambu Studio sliced PLA Basic on the P1S at 0.20 mm, floor down. The INA219 bosses start on the floor and slice without supports. The yellow PLA print profile places tree supports at the two 50 mm spare openings. The slice estimates 82.71 g including supports and 2 h 17 min.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
