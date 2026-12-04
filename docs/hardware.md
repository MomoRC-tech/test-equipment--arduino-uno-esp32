<a id="top"></a>

# 🔧 Hardware

🏠 [Overview](../README.md) › 🔧 Hardware › **Hardware**

What is inside the box, which controller owns which function, and how the PC finds each device.

> [!NOTE]
> **Status:** architecture selected. Part models, relay wiring and the connector pin map follow the [open items](open-items.md).

---

<a id="architecture"></a>

## 1. 🧩 Architecture

> [!TIP]
> **Selected:** one USB cable to an internal hub, powered by that cable alone (no charger or external supply). The Uno owns everything wired (RS-232 port 1, relays); RS-232 port 2 is a USB adapter; Bluetooth is a USB stick driven through the Windows Bluetooth stack.

| Function | Owner | Why |
| --- | --- | --- |
| RS-232 port 1 | Uno: AltSoftSerial (TX D9, RX D8) + MAX3232 at 5 V | Precise, scripted timing. Proven feed (19,200 8N1, zero errors in a 1-hour run with port 2 alongside) |
| RS-232 port 2 | USB–RS-232 adapter on the hub, pyserial | Hardware UART with handshake lines, no extra parts. USB latency, so no precise timing |
| Relay 1 | Uno D7 | 5 V logic, stable firmware |
| Relay 2 (later) | Uno D5, reserved | Housing keeps room for a second 26 × 50 mm module ; its jacks go on a spare-opening plate |
| Bluetooth (Classic + BLE) | USB Bluetooth stick on the hub | No firmware. The PC acts as the client, like a phone app: BLE through `bleak`, Classic SPP as a Windows COM port |
| Wi-Fi | The PC's own Wi-Fi adapters, outside the box | Already present |
| Expansion | Free Uno pins (D2–D4, D10–D13, A0–A5) | Wired inside the opened box; new connectors go on a spare-opening plate |

> [!TIP]
> **Selected:** TP-Link UB600 Bluetooth 6.0 Nano USB adapter (Classic + BLE; driver from Windows Update or [TP-Link](https://www.tp-link.com/en/support/download/ub600/)). Ordered. Wi-Fi tests keep the PC's separate TP-Link Nano adapter, so Bluetooth and Wi-Fi never share one radio.

On arrival:

- [ ] Note the hardware version and hardware ID (Device Manager › Properties › Details › Hardware IDs) here.
- [ ] Check a BLE scan with `bleak` and one Bluetooth Classic SPP connection through its COM port.

Windows runs one Bluetooth adapter at a time: the stick is the PC's Bluetooth. An ESP32 for device emulation or precise fault injection is an [optional later addition](open-items.md#hardware).

Only one UART on the Uno: the hardware UART belongs to USB, and SoftwareSerial next to AltSoftSerial corrupts reception. AltSoftSerial also takes D10's PWM, so D10 stays a plain GPIO.

<a id="relays"></a>

### 1.1 Relay module

> [!TIP]
> **Selected:** the owner's 1-channel 5 V relay module (red PCB, "1 Relay Module high/low level trigger"), jumper set to **H** (high-level trigger), so it matches the sketch default (D7 active HIGH).

| Property | Value |
| --- | --- |
| PCB | 26 × 50 mm, four corner mounting holes |
| Relay | JQC-3FF-S-Z, 5 V DC coil, changeover contact (COM, NO, NC on a 3-way screw terminal) |
| Contact rating (relay print) | 10 A 30 V DC, 10 A 250 V AC |
| Coil current | ~72 mA (0.36 W coil, typical datasheet value) |
| Input side | 3-way screw terminal (supply, ground, IN), optocoupler, driver transistor, flyback diode, LEDs for power and relay state |

Jacks: two female 4 mm jacks per relay, **COM** and **NC**, labelled with the contact name. The load stays powered while the relay rests and is cut while it is energised; the supply return runs outside the box. NO is not brought out.

In H mode a floating IN leaves the relay off, so it stays off while the Uno boots or is unplugged. Check this once on the bench.

---

<a id="usb"></a>

## 2. 🔌 USB hub and device identification

- PC USB port → internal hub → Uno, adapter, Bluetooth stick on fixed, labelled ports. Bus-powered from that one port.
- Estimated draw (typical datasheet figures, not measured): Uno ~50 mA, adapter ~20 mA, stick 30–50 mA, hub 30–50 mA (bare board) or 100–200 mA (multiport hub), each relay ~70 mA while switched. Total about 0.13–0.32 A, up to about 0.46 A with both relays switched. Relays rest de-energised (load on NC).
- Use a USB 3 or USB-C port (900 mA or more) for margin; a 500 mA USB 2 port is enough only with a bare hub board.
- Hub board on printed standoffs, short right-angle cables with strain relief.
- The host tool finds devices by identity, never by COM number:

| Device | Identified by |
| --- | --- |
| Uno | ID command (`UNO/1` → `UNO/1 READY`) |
| Bluetooth stick | The Windows Bluetooth adapter (the only one on the PC); no COM port |
| Adapter | Fixed hub port: the last part of the USB location path (for example `…4.2`). The tool never probes it, since probe bytes would reach the RS-232 line |

> [!TIP]
> **Selected:** port 2 is the owner's existing Akyga AK-CO-02 USB–RS-232 cable (CH340, `1A86:7523`, no serial number, 1 m, male DE-9 with thumbscrews), unmodified.

The Uno and the adapter share VID:PID `1A86:7523` and have no USB serial number, so VID/PID alone cannot tell them apart.

---

<a id="housing"></a>

## 3. 📦 Housing outline

| Feature | Form |
| --- | --- |
| RS-232 | Two male DE-9 panel sockets with hex posts, PC pinout (TX pin 3, RX pin 2, GND pin 5). Port 2: a DB9 panel-mount extension (male panel end, female inside) that the adapter plugs into |
| Relays | Two female 4 mm lab jacks per channel: COM and NC. Label at the jacks: **max. 30 V DC / 5 A**. Internal wiring at least 0.75 mm² |
| Spare openings | Two openings, 50 × 25 mm clear, closed by separate 3 mm printed blanking plates with an edge lip, each held by 2 × M3 screws into heat-set inserts. One size for all plates; a custom plate later carries an extra connector (for example relay 2 jacks, a DE-9, a screw terminal). Uno headers are not exposed |
| Access | Easy to open for internal wiring |
| Radio | Bluetooth stick at a plastic wall, away from relays, wiring and any metal hub case |

CAD: SolidCraft, sources and exports in `cad/`.

> [!WARNING]
> The relay jacks switch external supplies (for example 12 V bench power). Stay within 30 V DC and 5 A, fuse the supply at 5 A or less, and never connect mains voltage.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
