<a id="top"></a>

# 🧪 MoBench-Uno

A reusable bench instrument that an AI agent (or a person) controls over USB: two RS-232 ports, switchable relays and Bluetooth. The ports and relays sit in a 3D-printed housing with two USB cables to the PC; the Bluetooth stick plugs straight into the PC.

> [!NOTE]
> **Status:** hardware selected ([open items](docs/open-items.md)); no USB hub. Uno firmware and host tool: v1 bench fixture, protocol v2 in progress. Housing: layout in progress. The Uno part grows out of the [Becker bench fixture](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/firmware/uno_bench/README.md).

---

<a id="goal"></a>

## 1. 🎯 Goal and scope

| Instrument | Role |
| --- | --- |
| Arduino Uno | Wired instrument with stable firmware: RS-232 port 1 (precisely timed), relay channels; free pins wired inside the box when needed |
| USB–RS-232 adapter | RS-232 port 2: a hardware UART with handshake lines, driven directly from Python |
| Bluetooth USB stick | Bluetooth Classic and BLE through the Windows stack; the PC acts as the client. Wi-Fi tests use the PC's own adapters |
| Housing | 3D-printed, easy to open, DE-9 sockets, 4 mm lab jacks per relay, blanked spare openings for custom connector plates; powered by the Uno's USB cable |

```mermaid
flowchart LR
  PC["PC / AI agent"] -->|USB cable 1| UNO["Arduino Uno"]
  PC -->|USB cable 2| ADP["USB–RS-232 adapter"]
  PC --- BT["Bluetooth stick<br/>(in a PC port)"]
  UNO -->|MAX3232| P1["DE-9 port 1"]
  ADP --> P2["DE-9 port 2"]
  UNO --> REL["Relays → 4 mm jacks"]
```

Details: [hardware](docs/hardware.md).

---

<a id="start"></a>

## 2. 🚀 Where to start

| You want to | Read |
| --- | --- |
| Understand the parts and wiring | [Hardware](docs/hardware.md) |
| Flash the Uno, use the host tool and the USB protocol | [Manual](docs/manual.md) |
| See what is still undecided | [Open items](docs/open-items.md) |
| Work on this repo as an agent | [AGENTS.md](AGENTS.md) |

Folders: `firmware/uno/` (Uno sketch), `tools/` (Python host tool and tests). Planned: `cad/` (SolidCraft source and STL/3MF exports), `docs/howto/`, `docs/images/`.

---

<a id="license"></a>

## 3. 📜 License

[Apache License 2.0](LICENSE).

<kbd>[⬆️ Back to top](#top)</kbd>
