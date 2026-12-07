<a id="top"></a>

# 📖 Manual

🏠 [Overview](../README.md) › 📖 Manual › **Manual**

How to flash the Uno and control the box from the PC.

> [!NOTE]
> **Status:** [D4 reset and automatic release](hardware.md#esp32-reset) were verified on the Becker bridge with Uno firmware 0.2.0. Firmware 0.2.1 adds the same pull-low-only guard to D3 for an optional ESP32 BOOT lead.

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

<a id="esp32-reset"></a>

### 2.1 Reset an ESP32 with the Uno

Identify the Uno USB port and use the [D4 reset wiring](hardware.md#esp32-reset).

| Host option | Effect on EN |
| --- | --- |
| `--boot-low D4` | Pulls EN low to hold the ESP32 in reset. Firmware releases D4 after 15 seconds. |
| `--boot-release D4` | Releases EN so the ESP32 can boot. |

For a timed hold and release on a single connection, use the GPIO commands in the [USB protocol](#protocol). Each host CLI call opens the Uno port and may release D4 as the Uno resets.

With the [optional D3 BOOT lead](hardware.md#esp32-reset), use one Uno connection to enter the ESP32 serial bootloader. Send `GPIO D3 OUT0` to hold BOOT low, `GPIO D4 OUT0` to assert reset, then `GPIO D4 IN` to release reset while BOOT is still low. Send `GPIO D3 IN` to release BOOT after the ESP32 starts in download mode. Each low hold times out after 15 seconds. [Espressif boot mode guide](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)

For reset acceptance, start with the ESP32 application running. Hold EN low and confirm the ESP32 stays in reset. Release EN and verify that the application boots using its serial boot log or another application-level signal. Repeat with the 15-second automatic release on one Uno connection. Remove the temporary reset lead before returning the device to service.

<a id="esp32-flash"></a>

### 2.2 Flash an ESP32 directly over USB

Power off both boards and disconnect the Uno reset lead and any optional BOOT lead before standalone USB flashing. Connect the ESP32 to the PC over its own USB cable and set `$EspPort` to its identified port.

On an ESP32 board with automatic bootloader entry, esptool uses the ESP32 USB interface to control EN and GPIO0. For a board with manual bootloader entry, follow the board’s BOOT and reset sequence. [Espressif boot mode guide](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)

Set `$FlashArgs` to the approved `write-flash` arguments for the ESP32 build. This command uses automatic bootloader entry and resets the ESP32 after writing.

```powershell
python -m esptool --port $EspPort --before default-reset --after hard-reset write-flash @FlashArgs
```

Verify that the flashed application starts.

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
| `GPIO <pin> IN` / `PULLUP` / `OUT0` / `OUT1` | `OK`, `ERR pin` for unavailable pins, or `ERR mode` for `PULLUP` and `OUT1` on protected pins | v2 ✅ |
| `GPIO <pin>?` | `GPIO <digital pin number> 0` or `1` for the sampled level, or `ERR pin` | v2 ✅ |
| `ADC <pin>?` | `ADC <pin> <0–1023>` (0–5 V) | v2 |
| Anything else | `ERR` (v2: `ERR <reason>`) | v1 ✅ |

A request whose first byte is `D` is always port-1 data, so no command starts with `D`.

Relay channels other than 1 add their number to `CUT` and `RESTORED` (for example `RESTORED 2`). An unfitted channel returns `ERR channel`. `CYCLE` equals `REL 1 CYCLE 5000`.

GPIO accepts D2–D4, D10–D13 and A0–A3. Use a pin label such as `D4` or `A0`, or its digital number (`4` or `14`). A4/A5 are reserved for the INA219. After startup or reset, all relays are off and all GPIO-controlled pins are inputs with no pull-up. Each `OUT0` starts a 15-second hold, after which the Uno returns that pin to input without sending a reply. Changing the mode cancels the hold. `OUT0` loads LOW before enabling output.

D4 (ESP32 reset) and D3 (optional ESP32 BOOT, from firmware 0.2.1) accept only `IN` and `OUT0`. See the [ESP32 wiring](hardware.md#esp32-reset).

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
