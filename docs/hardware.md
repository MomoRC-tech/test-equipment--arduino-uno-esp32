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
> **Selected:** one USB cable to an internal hub, powered by that cable alone (no charger or external supply). The Uno owns everything wired (RS-232 port 1, relays, ESP32 reset); the ESP32 is radio only; RS-232 port 2 is a separate USB adapter.

| Function | Owner | Why |
| --- | --- | --- |
| RS-232 port 1 | Uno: AltSoftSerial (TX D9, RX D8) + MAX3232 at 5 V | Precise, scripted timing. Proven feed (19,200 8N1, zero errors in a 1-hour run with port 2 alongside) |
| RS-232 port 2 | USB–RS-232 adapter on the hub, pyserial | Hardware UART with handshake lines, no extra parts. USB latency, so no precise timing |
| Relay 1 | Uno D7 | 5 V logic; stays available while the ESP32 is reflashed |
| Relay 2 | Uno, pin reserved | Space and pin kept free |
| ESP32 reset | Uno D6 via 1 kΩ to ESP32 EN | Recover a hung ESP32 without unplugging it |
| Wi-Fi, Bluetooth | ESP32 | Reflashed per test, so it carries nothing wired |
| Quick wiring | Uno headers | Reachable with the housing closed |

Only one UART on the Uno: the hardware UART belongs to USB, and SoftwareSerial next to AltSoftSerial corrupts reception.

---

<a id="usb"></a>

## 2. 🔌 USB hub and device identification

- PC USB port → internal hub → Uno, adapter, ESP32 on fixed, labelled ports. Bus-powered: use a PC port rated for at least 900 mA (USB 3 or USB-C); a USB 2 port's 500 mA does not cover the peaks.
- Estimated draw (typical datasheet figures, not measured): 0.25–0.45 A, peaks 0.7–0.9 A during ESP32 Wi-Fi bursts with a relay switched. Relays rest de-energised (load on NC), so they draw only while switched.
- Hub board on printed standoffs, short right-angle cables with strain relief.
- The host tool finds devices by identity, never by COM number:

| Device | Identified by |
| --- | --- |
| Uno | ID command (`UNO/1` → `UNO/1 READY`) |
| ESP32 | ID command in its base firmware |
| Adapter | Fixed hub port: the last part of the USB location path (for example `…4.2`). The tool never probes it, since probe bytes would reach the RS-232 line |

> [!TIP]
> **Selected:** port 2 is the owner's existing Akyga AK-CO-02 USB–RS-232 cable (CH340, `1A86:7523`, no serial number, 1 m, male DE-9 with thumbscrews), unmodified.

The Uno and the adapter share VID:PID `1A86:7523` and have no USB serial number, so VID/PID alone cannot tell them apart.

---

<a id="esp32-reset"></a>

## 3. 🔁 ESP32 reset from the Uno

| Uno | ESP32 |
| --- | --- |
| D6 → 1 kΩ | EN |
| GND | GND (direct wire) |

Drive D6 open-drain only: idle = `INPUT` without pull-up, reset = `OUTPUT LOW` for about 100 ms. Flashing keeps using the ESP32's own USB auto-reset.

> [!WARNING]
> EN is a 3.3 V input. Never drive D6 HIGH or use `INPUT_PULLUP`: the Uno's 5 V would reach the ESP32.

---

<a id="housing"></a>

## 4. 📦 Housing outline

| Feature | Form |
| --- | --- |
| RS-232 | Two male DE-9 panel sockets with hex posts, PC pinout (TX pin 3, RX pin 2, GND pin 5). Port 2: a DB9 panel-mount extension (male panel end, female inside) that the adapter plugs into |
| Relays | Female 4 mm lab jacks per channel |
| Spare pins | One connector for GPIO and 5 V |
| Access | Easy to open; Uno headers reachable |
| Radio | ESP32 at a plastic wall, antenna not shielded by relays or wiring |

CAD: SolidCraft, sources and exports in `cad/`.

> [!WARNING]
> The relay jacks switch external supplies (for example 12 V bench power). Feed them from a fused supply and use a relay module with a driver transistor and flyback diode.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
