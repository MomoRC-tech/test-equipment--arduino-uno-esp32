<a id="top"></a>

# 📋 Open items

🏠 [Overview](../README.md) › 📋 Project › **Open items**

Decisions still needed before building, in the order they will be asked. The owner decides each one separately; the answer then moves to its owning page.

> [!NOTE]
> **Status:** repository name, visibility (public), license (Apache-2.0), folder layout, the port-2 adapter and its panel mount, USB-only power and the Bluetooth stick (TP-Link UB600, ordered) instead of an ESP32, relay module 1, its COM/NC jacks the 30 V DC / 5 A limit relay 2 later (D5 reserved), and two blanked 50 × 25 mm spare openings instead of exposed headers, and protocol v2 as a superset of v1 decided. Everything below is open.

---

<a id="hardware"></a>

## 1. 🔧 Hardware

- [ ] USB hub (owner decides later). Depends on whether a PC USB-C port is usable:
  - USB-C port usable → the owner's spare Hiearcool 8-in-1 USB-C hub (3 × USB-A; its unused chips draw an estimated 100–200 mA).
  - Otherwise → a bare FE1.1s 4-port USB 2 hub board on a USB 3 port.
  - Candidate PC port: the VIA VL805 PCIe USB 3 card (`1106:3483`); check its connector types and whether its auxiliary power lead is connected.
- [ ] Optional, later: an ESP32 (WROOM-32 DevKitC) for Bluetooth device emulation and precise fault injection. Needs its own hub port, an ID command, a Uno reset line (D6 via 1 kΩ to EN, open-drain only, since EN is 3.3 V), a buffer capacitor for Wi-Fi bursts and a place at a plastic wall.

---

<a id="software"></a>

## 2. 💻 Software

- [ ] Uno USB protocol v2: versioned, INFO/capability query, port-1 baud and format, TX, RX capture and readback, relay ON/OFF/CYCLE per channel, GPIO read/write. v2 is a superset of v1: `UNO/1`, `D…` and `CYCLE` keep their exact behaviour, so the Becker tools work unchanged.
- [ ] Python host tool: finds the Uno by ID and the adapter by hub port; one API for port 1, port 2, relays and Bluetooth (BLE through `bleak`, Classic SPP through its COM port).

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
