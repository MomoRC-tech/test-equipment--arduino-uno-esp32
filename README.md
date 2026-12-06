<a id="top"></a>

# 🧪 MoBench-Uno

A reusable bench instrument that an AI agent (or a person) controls over USB: two RS-232 ports, switchable relays and Bluetooth. The Uno with RS-232 port 1 and the relays sits in a 3D-printed housing on one USB cable; the RS-232 port-2 adapter and the Bluetooth stick stay outside, each on its own PC port.

> [!NOTE]
> **Status:** hardware selected ([open items](docs/open-items.md)); no USB hub. Uno firmware and host tool: v1 bench fixture, protocol v2 in progress. [Housing prototype CAD](docs/hardware.md#printing) is ready for print and fit checks. The Uno part grows out of the [Becker bench fixture](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/main/firmware/uno_bench/README.md).

---

<a id="goal"></a>

## 1. 🎯 Goal and scope

| Instrument | Role |
| --- | --- |
| Arduino Uno | Wired instrument with stable firmware: RS-232 port 1 (precisely timed), relay channels; free pins wired inside the box when needed |
| USB–RS-232 adapter | RS-232 port 2, standalone outside the housing: a hardware UART with handshake lines, driven directly from Python |
| Bluetooth USB stick | Bluetooth Classic and BLE through the Windows stack; the PC acts as the client. Wi-Fi tests use the PC's own adapters |
| Housing | 3D-printed, easy to open, DE-9 socket for port 1, 4 mm lab jacks per relay, lid-retained slide-in plates for spare openings; powered by the Uno's USB cable |

```mermaid
flowchart LR
  PC["PC / AI agent"] -->|USB| UNO["Arduino Uno<br/>(in the housing)"]
  PC -->|USB| ADP["USB–RS-232 adapter<br/>(standalone)"]
  PC --- BT["Bluetooth stick<br/>(in a PC port)"]
  UNO -->|MAX3232| P1["DE-9 port 1"]
  ADP --> P2["DE-9 port 2<br/>(adapter's own plug)"]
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
| Set up and use the bench from another project | [MomoRC MoBench-Uno skill](https://github.com/MomoRC-tech/Momos-AI-Skills-and-plugins/blob/main/plugins/momorc-workflows/skills/momorc-test-bench/SKILL.md) (requires access to the MomoRC skills repository) |
| Work on this repo as an agent | [AGENTS.md](AGENTS.md) |

Folders: [`cad/`](cad/) (Fusion 360 archive and STL/3MF exports), `firmware/uno/` (Uno sketch), `tools/` (Python host tool and tests).

---

<a id="license"></a>

## 3. 📜 License

[Apache License 2.0](LICENSE).

<kbd>[⬆️ Back to top](#top)</kbd>
