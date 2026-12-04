<a id="top"></a>

# 📋 Open items

🏠 [Overview](../README.md) › 📋 Project › **Open items**

Decisions still needed before building, in the order they will be asked. The owner decides each one separately; the answer then moves to its owning page.

> [!NOTE]
> **Status:** name (MoBench-Uno), repository name, visibility (public), license (Apache-2.0), folder layout, the port-2 adapter as a standalone cable outside the housing, no USB hub (housing on one USB cable; adapter and Bluetooth stick in their own PC ports), USB-only power and the Bluetooth stick (TP-Link UB600, ordered) instead of an ESP32, relay module 1, its COM/NC jacks and the 30 V DC / 5 A limit, relay 2 later (D5 reserved), two blanked 50 × 25 mm spare openings instead of exposed headers, PETG housing in the look of the Becker bridge, and protocol v2 as a superset of v1 decided. Everything below is open.

---

<a id="hardware"></a>

## 1. 🔧 Hardware

- [ ] Add a screw-free access hatch in the main lid over the Uno header rows. Proposed: rear lift-off hinge, thumb latch and stop past vertical so the hatch stays open during use. Check reach to the installed Uno headers and clearance to the glued MAX3232.
- [ ] Port-2 adapter: on the bench PC (CH340 driver 3.9.2024.9) Windows opens it only up to 19,200 baud; 38,400 and above fail with "device not functioning". Replug it and retest to tell a stuck chip from a real limit.
- [ ] Optional, later: an ESP32 (WROOM-32 DevKitC) for Bluetooth device emulation and precise fault injection. Needs its own USB cable, an ID command, a Uno reset line (D6 via 1 kΩ to EN, open-drain only, since EN is 3.3 V), a buffer capacitor for Wi-Fi bursts and a place at a plastic wall.
- [ ] Print the [PETG bridge coupon](hardware.md#printing) before the full housing. Check clear height below the bridge.
- [ ] Fit one printed [blanking plate](hardware.md#printing) in each opening. Check that it slides by hand and the fitted lid captures it.
- [ ] Trial-fit the Uno/MAX3232 and relay PCBs, plug in the USB-B cable, and check the DE-9 and 4 mm jack bodies, rear nuts and wiring access against the [CAD dimensions](hardware.md#printing).

---

<a id="software"></a>

## 2. 💻 Software

- [ ] Uno protocol v2: implement the commands in the [manual](manual.md#protocol) one at a time (INFO, REL, BAUD/RX, GPIO/ADC).
- [ ] Opening the Uno port resets it (DTR auto-reset), so relay states do not survive a reconnect. Options: keep one long-lived connection in the host tool, open without asserting DTR, or a 10 µF capacitor RESET–GND (blocks USB uploads while fitted).
- [ ] Python host tool: finds the Uno by ID and the adapter by its PC port; one API for port 1, port 2, relays and Bluetooth (BLE through `bleak`, Classic SPP through its COM port).

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
