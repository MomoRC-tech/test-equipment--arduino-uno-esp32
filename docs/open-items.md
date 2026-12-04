<a id="top"></a>

# 📋 Open items

🏠 [Overview](../README.md) › 📋 Project › **Open items**

Decisions still needed before building, in the order they will be asked. The owner decides each one separately; the answer then moves to its owning page.

> [!NOTE]
> **Status:** repository name, visibility (public), license (Apache-2.0) and folder layout decided. Everything below is open.

---

<a id="hardware"></a>

## 1. 🔧 Hardware

- [ ] USB–RS-232 adapter: chip and VID/PID (FTDI with serial number, or CH340/PL2303); can its DE-9 mount through the housing wall?
- [ ] USB hub model with external 5 V input. Budget: two relay coils (~70 mA each, typical) plus ESP32 Wi-Fi peaks (250–500 mA, typical) can exceed a USB 2 port's 500 mA.
- [ ] ESP32 variant: WROOM-32 DevKitC with PCB antenna, or -32U with external antenna.
- [ ] Relays: module, trigger polarity, DC contact rating, which contacts reach the jacks (proposal: switch + only, − passes through, default via NC), relay 2 now or later.
- [ ] Optional: hard power-cycle of the ESP32 (relay 2 or MOSFET) under Uno control.
- [ ] Optional: jumpered serial link Uno → ESP32 for wired-to-wireless tests (open by default).
- [ ] Spare-pin connector type and pin map.

---

<a id="software"></a>

## 2. 💻 Software

- [ ] Uno USB protocol v2: versioned, INFO/capability query, port-1 baud and format, TX, RX capture and readback, relay ON/OFF/CYCLE per channel, `ESPRESET`, GPIO read/write. Stay compatible with the Becker `tools/uno_bench.py`, or migrate it.
- [ ] Python host tool: finds all three devices by ID and VID/PID; one API for port 1, port 2, relays, ESP32 reset and the ESP32.
- [ ] ESP32 base firmware: ID command and the first radio test functions.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
