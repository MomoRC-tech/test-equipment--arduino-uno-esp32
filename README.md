<a id="top"></a>

# 🧪 Generic test box: Arduino Uno + ESP32

A reusable bench instrument that an AI agent (or a person) controls over **one USB cable**: two RS-232 ports, switchable relays and a Wi-Fi/Bluetooth radio, in a 3D-printed housing.

> [!NOTE]
> **Status:** repository set up. Hardware choices are being decided one at a time ([open items](docs/open-items.md)). No firmware, host tool or housing yet. The Uno part grows out of the [Becker bench fixture](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/firmware/uno_bench/README.md).

---

<a id="goal"></a>

## 1. 🎯 Goal and scope

| Instrument | Role |
| --- | --- |
| Arduino Uno | Wired instrument with stable firmware: RS-232 port 1 (precisely timed), relay channels, ESP32 reset, headers for quick wiring |
| USB–RS-232 adapter | RS-232 port 2: a hardware UART with handshake lines, driven directly from Python |
| ESP32 | Radio instrument only (Wi-Fi, Bluetooth Classic, BLE). Reflashed per test |
| Housing | 3D-printed, easy to open, DE-9 sockets, 4 mm lab jacks per relay, spare-pin connector; powered by the USB cable alone |

```mermaid
flowchart LR
  PC["PC / AI agent"] -->|one USB cable| HUB["USB hub<br/>(bus-powered)"]
  HUB --> UNO["Arduino Uno"]
  HUB --> ADP["USB–RS-232 adapter"]
  HUB --> ESP["ESP32"]
  UNO -->|MAX3232| P1["DE-9 port 1"]
  ADP --> P2["DE-9 port 2"]
  UNO --> REL["Relays → 4 mm jacks"]
  UNO -->|reset line| ESP
```

Details: [hardware](docs/hardware.md).

---

<a id="start"></a>

## 2. 🚀 Where to start

| You want to | Read |
| --- | --- |
| Understand the parts and wiring | [Hardware](docs/hardware.md) |
| See what is still undecided | [Open items](docs/open-items.md) |
| Work on this repo as an agent | [AGENTS.md](AGENTS.md) |

Planned folders: `firmware/uno/`, `firmware/esp32/`, `tools/` (Python host tool and tests), `cad/` (SolidCraft source and STL/3MF exports), `docs/manual.md`, `docs/howto/`, `docs/images/`.

---

<a id="license"></a>

## 3. 📜 License

[Apache License 2.0](LICENSE).

<kbd>[⬆️ Back to top](#top)</kbd>
