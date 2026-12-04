<a id="top"></a>

# 📖 Manual

🏠 [Overview](../README.md) › 📖 Manual › **Manual**

How to flash the Uno and control the box from the PC.

> [!NOTE]
> **Status:** Uno firmware 0.1.0 with the v1 commands, `INFO` and `REL`. All three checked live on the bench Uno. The other v2 commands are being added one at a time; [section 3](#protocol) marks which ones work.

---

<a id="flash"></a>

## 1. ⚡ Flash the Uno

Requires `arduino-cli` with the `arduino:avr` core, AltSoftSerial 1.4 and Python with `pyserial`.

```powershell
arduino-cli lib install AltSoftSerial@1.4.0
arduino-cli compile --upload --port COM9 --fqbn arduino:avr:uno firmware/uno
```

`COM9` is the Uno on the bench PC; check yours with `python -m serial.tools.list_ports -v` (the Uno answers `UNO/1`, the adapter does not). Only one program may open the Uno's COM port. Opening it resets the Uno; the host tool waits 2 s before its first request.

> [!IMPORTANT]
> Each host tool call reopens the port, which resets the Uno and releases the relay. `--relay on` therefore lasts only until the next call; keep one connection open (Python API) to hold a relay on.

---

<a id="host-tool"></a>

## 2. 🐍 Host tool

```powershell
python tools/uno_bench.py COM9 --replay clip.nmea   # send a file (≤ 1,536 bytes) once per second on port 1
python tools/uno_bench.py COM9 --cycle              # one 5 s cut on relay 1
python tools/uno_bench.py COM9 --info               # firmware version and capabilities
python tools/uno_bench.py COM9 --relay on           # energise relay 1 (load cut); off / state
python tools/uno_bench.py COM9 --cycle --cycle-ms 1500
python tools/uno_bench.py COM9 --replay clip.nmea --cycle-after 15
```

Run the tests (no hardware needed). The firmware's protocol core (`firmware/uno/box_protocol.h`) is plain C++ and is tested natively with g++ in WSL:

```powershell
cd tools; python -m unittest; cd ..
wsl g++ -std=c++17 -Wall -Wextra -Werror -o /tmp/box_test firmware/uno/test/test_box_protocol.cpp
wsl /tmp/box_test
```

---

<a id="protocol"></a>

## 3. 🔌 USB protocol

115,200 baud. Requests start and end with `C0`; SLIP escapes `DB DC` for `C0` and `DB DD` for `DB`. One request at a time; replies are CR/LF-terminated text lines. Protocol v2 is a superset of v1, so tools written for v1 keep working.

| Request | Reply | Since |
| --- | --- | --- |
| `UNO/1` | `UNO/1 READY`; required before the other commands | v1 ✅ |
| `D` + 1–64 bytes | `QUEUED` once all bytes are queued for port 1 | v1 ✅ |
| `CYCLE` | `CUT`, then `RESTORED` after 5 s on relay 1; `BUSY` during a cut | v1 ✅ |
| `INFO` | `INFO proto=2 fw=<version> relays=<n> port1=<baud>` | v2 ✅ |
| `BAUD <rate>` | `OK`, or `ERR baud`. 1,200–57,600, 8N1 only | v2 |
| `RX` | `RX <hex bytes>`, plus `OVF` if the 256-byte buffer overflowed. Reading clears the buffer | v2 |
| `REL <n> ON` / `OFF` | `OK`; `BUSY` during a cycle. ON = energised: the load on COM/NC is cut | v2 ✅ |
| `REL <n> CYCLE <ms>` | `CUT`, then `RESTORED`. 100–60,000 ms (`ERR ms`); `BUSY` during a cycle; `ERR on` while the relay is ON | v2 ✅ |
| `REL <n>?` | `REL <n> ON` or `OFF` | v2 ✅ |
| `GPIO <pin> IN` / `PULLUP` / `OUT0` / `OUT1` | `OK`, or `ERR pin` | v2 |
| `GPIO <pin>?` | `GPIO <pin> 0` or `1` | v2 |
| `ADC <pin>?` | `ADC <pin> <0–1023>` (0–5 V) | v2 |
| Anything else | `ERR` (v2: `ERR <reason>`) | v1 ✅ |

A request whose first byte is `D` is always port-1 data, so no command starts with `D`.

Relay channels other than 1 add their number to `CUT` and `RESTORED` (for example `RESTORED 2`); an unfitted channel returns `ERR channel`. `CYCLE` equals `REL 1 CYCLE 5000`. GPIO and ADC accept only the free pins D2–D4, D10–D13 and A0–A5. After a start or reset all relays are off and all free pins are inputs.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
