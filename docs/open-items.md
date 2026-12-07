<a id="top"></a>

# 📋 Open items

🏠 [Overview](../README.md) › 📋 Project › **Open items**

Decisions still needed before building, in the order they will be asked. The owner decides each one separately; the answer then moves to its owning page.

> [!NOTE]
> **Status:** name (MoBench-Uno), repository name, visibility (public), license (Apache-2.0), folder layout, the port-2 adapter as a standalone cable outside the housing, no USB hub (housing on one USB cable; adapter and Bluetooth stick in their own PC ports), USB-only power and the Bluetooth stick (TP-Link UB600, ordered) instead of an ESP32, relay module 1, its COM/NC jacks and the 30 V DC / 5 A limit, relay 2 later (D5 reserved), two blanked 50 × 25 mm spare openings instead of exposed headers, PETG housing in the look of the Becker bridge, and protocol v2 as a superset of v1 decided. Everything below is open.

---

<a id="hardware"></a>

## 1. 🔧 Hardware

- [ ] Confirm the [INA219 module](hardware.md#load-monitor) operating limits. Check shunt tolerance and power rating, PCB and terminal limits, and input voltage margin during switching. Validate the intended continuous current and any short peak with a current-limited source and a reference meter.
- [ ] The INA219 now sits in the jack path before the relay ([wiring](hardware.md#load-monitor)). The panel marking of 30 V DC / 5 A exceeds the INA219 limits (26 V inputs, ±3.2 A range with the R100 shunt). Decide the new jack rating and marking.
- [ ] Redraw the [KiCad schematic](../electronics/schematic/mobench-uno.kicad_pro) and its SVG export with the INA219 before the relay (input jack → `VIN+`, `VIN−` → `COM`, `NC` → output jack) and remove the separate `VIN−` screw terminal.
- [ ] Approve the INA219 panel connector layout for the [shared-ground wiring](hardware.md#load-monitor). Keep the existing direct COM/NC rating available.
- [ ] Fit the Hailege INA219 on the [printed bosses](hardware.md#printing) when it arrives. Check the estimated hole pattern, screw fit, blanking plate clearance and the wire bend beside the relays.
- [ ] Reprint the yellow PLA base and inspect the opening bridges after support removal.
- [ ] Check that the [header insert](hardware.md#printing) sits flush and lifts by hand. With it out, try plugging leads directly into the installed Uno and check clearance around the glued MAX3232.
- [ ] Port-2 adapter: on the bench PC (CH340 driver 3.9.2024.9) Windows opens it only up to 19,200 baud; 38,400 and above fail with "device not functioning". Replug it and retest to tell a stuck chip from a real limit.
- [ ] Optional, later: an ESP32 (WROOM-32 DevKitC) for Bluetooth device emulation and precise fault injection. Needs its own USB cable, an ID command, a Uno reset line (D6 via 1 kΩ to EN, open-drain only, since EN is 3.3 V), a buffer capacitor for Wi-Fi bursts and a place at a plastic wall.
- [ ] Print the [PETG bridge coupon](hardware.md#printing) before the full housing. Check clear height below the bridge.
- [ ] Fit one printed [blanking plate](hardware.md#printing) in each opening. Check that it slides by hand and the fitted lid captures it.
- [ ] Trial-fit the Uno/MAX3232 and relay PCBs, plug in the USB-B cable, and check the DE-9 and 4 mm jack bodies, rear nuts and wiring access against the [CAD dimensions](hardware.md#printing).

---

<a id="software"></a>

## 2. 💻 Software

- [ ] Add a read-only `MEAS?` request for the [external load monitor](hardware.md#load-monitor) to the existing USB protocol. Return load voltage in mV and signed current in mA, with explicit sensor and range errors. Keep A4/SDA and A5/SCL reserved when implementing ADC.
- [ ] Uno protocol v2: implement the remaining [manual](manual.md#protocol) commands (BAUD, RX, ADC).
- [ ] With the owner present, upload 0.2.0, measure D4 after reset, hold, release and timeout, then verify an [ESP32 flash over USB](manual.md#esp32-flash).
- [ ] Opening the Uno port resets it (DTR auto-reset), so relay states do not survive a reconnect. Options: keep one long-lived connection in the host tool, open without asserting DTR, or a 10 µF capacitor RESET–GND (blocks USB uploads while fitted).
- [ ] Python host tool: finds the Uno by ID and the adapter by its PC port; one API for port 1, port 2, relays and Bluetooth (BLE through `bleak`, Classic SPP through its COM port).

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
