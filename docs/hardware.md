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
> **Selected:** no USB hub. Two USB cables leave the box, each to its own PC port: the Uno's cable and the port-2 adapter's own lead. Each device is powered by its cable (no charger or external supply). The Uno owns everything wired (RS-232 port 1, relays); RS-232 port 2 is a USB adapter; Bluetooth is a USB stick in a PC port, driven through the Windows Bluetooth stack.

| Function | Owner | Why |
| --- | --- | --- |
| RS-232 port 1 | Uno: AltSoftSerial (TX D9, RX D8) + MAX3232 at 5 V | Precise, scripted timing. Proven feed (19,200 8N1, zero errors in a 1-hour run with port 2 alongside) |
| RS-232 port 2 | USB–RS-232 adapter on its own PC port, pyserial | Hardware UART with handshake lines, no extra parts. USB latency, so no precise timing |
| Relay 1 | Uno D7 | 5 V logic, stable firmware |
| Relay 2 (later) | Uno D5, reserved | Housing keeps room for a second 26 × 50 mm module; its jacks go on a spare-opening plate |
| Bluetooth (Classic + BLE) | USB Bluetooth stick in a PC port, outside the box | No firmware. The PC acts as the client, like a phone app: BLE through `bleak`, Classic SPP as a Windows COM port |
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

## 2. 🔌 USB connections and device identification

| Cable | From the box to | Powers |
| --- | --- | --- |
| Uno USB (A–B cable) | A fixed, labelled PC port | Uno, MAX3232, relays |
| Adapter lead (captive, 1 m) | A second fixed, labelled PC port | Adapter |
| — (Bluetooth stick) | Plugged straight into a PC port, not in the box | Stick |

- Estimated draw on the Uno cable (typical datasheet figures, not measured): Uno ~50 mA, MAX3232 a few mA, each relay ~70 mA while switched. About 0.13 A with one relay, 0.2 A with both. Any USB 2 port (500 mA) is enough. Relays rest de-energised (load on NC).
- The host tool finds devices by identity, never by COM number:

| Device | Identified by |
| --- | --- |
| Uno | ID command (`UNO/1` → `UNO/1 READY`) |
| Bluetooth stick | The Windows Bluetooth adapter (the only one on the PC); no COM port |
| Adapter | Fixed PC port: its USB location path. The tool never probes it, since probe bytes would reach the RS-232 line |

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
| Cable exit | The adapter's lead leaves through a strain relief; its excess is coiled inside |
| Material | PETG |
| Look | Follows the [Becker bridge housing](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md): rounded corners, ventilation slots |

CAD: SolidCraft, sources and exports in `cad/`.

<a id="part-sizes"></a>

### 3.1 Part sizes for the housing

| Part | Size | Source |
| --- | --- | --- |
| Arduino Uno clone (CH340G) | Board 68.6 × 53.4 mm; USB-B and barrel jack on one short edge | Standard Uno outline |
| Hailege MAX3232 board | Hot-glued onto the Uno; stays inside the Uno's outline | Owner |
| Relay module (each) | PCB 26 × 50 mm, four corner holes; relay body 15 mm above the PCB | Owner measurement |
| DE-9 panel connectors (port 1, port-2 extension) | Same panel connector as the Becker bridge: flange 31 × 12.6 × 1.0 mm, holes Ø3.1 mm at 25.0 mm; rear body 19.3 × 10.9 × 5.0 mm (8.0 mm with solder cups) | [Bridge housing](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md) |
| 4 mm lab jacks | M6 thread | Owner |
| Heat-set inserts | ruthex RX-M3x5.7 (Ø4.6 × 5.7 mm): bore Ø4.0 mm, at least 6.7 mm deep, at least 2.0 mm material around | Same inserts and printed-bore fit test as the [Becker bridge](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/docs/hardware/housing.md) |

> [!WARNING]
> The relay jacks switch external supplies (for example 12 V bench power). Stay within 30 V DC and 5 A, fuse the supply at 5 A or less, and never connect mains voltage.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
