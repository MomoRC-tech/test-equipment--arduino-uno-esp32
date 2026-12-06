<a id="top"></a>

# 📖 Manual

🏠 [Overview](../README.md) › 📖 Manual › **Manual**

How to flash the Uno and control the box from the PC.

> [!NOTE]
> **Status:** Uno firmware 0.2.0 adds GPIO and ESP32 BOOT control. The Uno build and unit tests pass. Live D4 measurements and an ESP32 flash are [pending](open-items.md#software).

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

<a id="esp32-flash"></a>

### 2.1 Flash an ESP32 over USB

Use the [D4 BOOT wiring](hardware.md#esp32-boot) and identify both USB ports before starting. The ESP32 USB interface must support resetting the chip through EN. ESP32 samples GPIO0 during reset. [Espressif boot mode guide](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)

Set `$UnoPort` and `$EspPort` to the identified ports. Set `$FlashArgs` to the ESP32 build's approved esptool `write-flash` arguments, including the image paths and flash addresses. Run the block together so esptool connects within 15 seconds of pulling BOOT low.

```powershell
python tools/uno_bench.py $UnoPort --boot-low D4
if ($LASTEXITCODE -ne 0) { throw "Could not pull ESP32 BOOT low" }
try {
    python -m esptool --port $EspPort --before default-reset --after no-reset write-flash @FlashArgs
    if ($LASTEXITCODE -ne 0) { throw "ESP32 flash failed" }
} finally {
    python tools/uno_bench.py $UnoPort --boot-release D4
    if ($LASTEXITCODE -ne 0) { Write-Warning "Release request failed. Allow the 15 s firmware timeout before resetting the ESP32." }
}
```

`--after no-reset` leaves the ESP32 in download mode at the end of the write. Once BOOT is released, ask esptool to read the flash ID from the running bootloader and then reset into the application. [Espressif esptool reset options](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/advanced-options.html)

```powershell
python -m esptool --port $EspPort --before no-reset --after hard-reset flash-id
```

Remove the [temporary lead](hardware.md#esp32-boot) before the device goes back into service.

For bench acceptance with the owner present, upload the Uno sketch and leave the ESP32 BOOT lead disconnected. Use a meter and a weak pull-up to 3.3 V. D4 should read near 3.3 V after reset, about 0 V within the `--boot-low D4` hold, and near 3.3 V after `--boot-release D4`. Repeat the hold without sending a release and check that D4 returns to about 3.3 V after 15 seconds. Confirm high impedance in each released state by swapping the weak pull-up for a weak pull-down and checking that D4 follows it. Remove the test pull resistor before connecting the BOOT lead. Run the flash sequence and verify the ESP32 starts the flashed application.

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
| `GPIO <pin> IN` / `PULLUP` / `OUT0` / `OUT1` | `OK`, `ERR pin` for unavailable pins, or `ERR mode` for D4 `PULLUP` or `OUT1` | v2 ✅ |
| `GPIO <pin>?` | `GPIO <digital pin number> 0` or `1` for the sampled level, or `ERR pin` | v2 ✅ |
| `ADC <pin>?` | `ADC <pin> <0–1023>` (0–5 V) | v2 |
| Anything else | `ERR` (v2: `ERR <reason>`) | v1 ✅ |

A request whose first byte is `D` is always port-1 data, so no command starts with `D`.

Relay channels other than 1 add their number to `CUT` and `RESTORED` (for example `RESTORED 2`). An unfitted channel returns `ERR channel`. `CYCLE` equals `REL 1 CYCLE 5000`.

GPIO accepts D2–D4, D10–D13 and A0–A3. Use a pin label such as `D4` or `A0`, or its digital number (`4` or `14`). A4/A5 are reserved for the INA219. After startup or reset, all relays are off and all GPIO-controlled pins are inputs with no pull-up. Each `OUT0` starts a 15-second hold, after which the Uno returns that pin to input without sending a reply. Changing the mode cancels the hold. `OUT0` loads LOW before enabling output.

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../README.md)</kbd>
