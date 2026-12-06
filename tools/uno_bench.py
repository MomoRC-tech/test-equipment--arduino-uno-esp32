"""Control RS-232 replay, relay power cuts and ESP32 BOOT on the Uno bench."""

import argparse
from pathlib import Path
import sys
import time


FEED_BAUD = 19200
FEED_FORMAT = "8N1"
CONTROL_BAUD = 115200
MAX_PAYLOAD = 64
MAX_REPLY_LINE = 128
MAX_REPLAY = 1536  # 80% of the bytes available in one second at 19200 8N1
END = b"\xc0"
ESC = b"\xdb"


def encode_frame(payload: bytes) -> bytes:
    return END + payload.replace(ESC, b"\xdb\xdd").replace(END, b"\xdb\xdc") + END


class UnoBench:
    """One synchronous owner of the fixture's USB serial port."""

    def __init__(self, port: str, timeout: float = 2.0):
        self.port = port
        self.timeout = timeout
        self.restore_deadline = None
        self.restored_at = None

    def __enter__(self):
        import serial

        self.serial = serial.Serial(self.port, CONTROL_BAUD, timeout=self.timeout,
                                    write_timeout=self.timeout)
        try:
            # Opening a Uno serial port can reset the AVR into its bootloader.
            time.sleep(2)
            self._request(b"UNO/1", b"UNO/1 READY")
        except BaseException:
            self.serial.close()
            raise
        return self

    def __exit__(self, *exc):
        self.serial.close()

    def _reply(self) -> bytes:
        reply = self.serial.readline(MAX_REPLY_LINE)
        if not reply.endswith(b"\n"):
            raise TimeoutError(f"{self.port}: no complete reply from the Uno bench sketch")
        return reply.rstrip(b"\r\n")

    def _record_restore(self) -> None:
        if self.restore_deadline is None:
            raise OSError(f"{self.port}: unexpected RESTORED reply")
        self.restored_at = time.monotonic()
        self.restore_deadline = None

    def _query(self, payload: bytes) -> bytes:
        packet = encode_frame(payload)
        if self.serial.write(packet) != len(packet):
            raise OSError(f"{self.port}: short write to Uno")
        reply = self._reply()
        if reply == b"RESTORED":
            self._record_restore()
            reply = self._reply()
        return reply

    def _request(self, payload: bytes, expected: bytes) -> None:
        reply = self._query(payload)
        if reply != expected:
            raise OSError(f"{self.port}: expected {expected!r}, received {reply!r}")

    def info(self) -> dict:
        """Return the INFO fields, for example {'proto': '2', 'fw': '0.1.0', ...}."""
        reply = self._query(b"INFO")
        words = reply.decode("ascii", "replace").split()
        if not words or words[0] != "INFO":
            raise OSError(f"{self.port}: expected INFO, received {reply!r} (v1 firmware?)")
        return dict(word.split("=", 1) for word in words[1:] if "=" in word)

    def write(self, payload: bytes) -> int:
        for offset in range(0, len(payload), MAX_PAYLOAD):
            self._request(b"D" + payload[offset:offset + MAX_PAYLOAD], b"QUEUED")
        return len(payload)

    def cycle(self, ms: int = None) -> None:
        """Cut relay 1 for ms milliseconds (100–60,000), or 5 s with the v1 CYCLE command."""
        if self.restore_deadline is not None:
            raise ValueError("a power cycle is already in progress")
        if ms is None:
            self._request(b"CYCLE", b"CUT")
            length = 5.0
        else:
            if not 100 <= ms <= 60000:
                raise ValueError("cycle length must be 100–60000 ms")
            self._request(b"REL 1 CYCLE %d" % ms, b"CUT")
            length = ms / 1000
        self.restored_at = None
        self.restore_deadline = time.monotonic() + length + self.timeout

    def relay(self, energised: bool) -> None:
        """Energise relay 1 (load on COM/NC cut) or release it (load powered)."""
        if self.restore_deadline is not None:
            raise ValueError("a power cycle is in progress")
        self._request(b"REL 1 ON" if energised else b"REL 1 OFF", b"OK")

    def relay_state(self) -> bool:
        """Return True while relay 1 is energised."""
        reply = self._query(b"REL 1?")
        if reply not in (b"REL 1 ON", b"REL 1 OFF"):
            raise OSError(f"{self.port}: expected relay state, received {reply!r}")
        return reply == b"REL 1 ON"

    def boot_low(self, pin: str) -> None:
        """Pull BOOT low until release, reset or the Uno's 15 s timeout."""
        self._boot(pin, b"OUT0")

    def boot_release(self, pin: str) -> None:
        """Release BOOT to a high-impedance input."""
        self._boot(pin, b"IN")

    def _boot(self, pin: str, mode: bytes) -> None:
        try:
            pin = pin.upper().encode("ascii")
        except UnicodeEncodeError:
            raise ValueError("use an Uno pin label such as D4 or 4") from None
        digits = pin[1:] if pin.startswith((b"D", b"A")) else pin
        if not digits.isdigit() or len(digits) > 2:
            raise ValueError("use an Uno pin label such as D4 or 4")
        self._request(b"GPIO " + pin + b" " + mode, b"OK")

    def poll_restored(self) -> bool:
        if self.restore_deadline is not None:
            if self.serial.in_waiting:
                reply = self._reply()
                if reply != b"RESTORED":
                    raise OSError(f"{self.port}: expected RESTORED, received {reply!r}")
                self._record_restore()
            elif time.monotonic() >= self.restore_deadline:
                raise TimeoutError(f"{self.port}: timed out waiting for relay restore acknowledgment")
        return self.restored_at is not None


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="Uno USB serial port, for example COM4")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--cycle", action="store_true", help="request one five-second cut")
    mode.add_argument("--replay", type=Path, help="repeat the bytes of a short file each second")
    mode.add_argument("--info", action="store_true", help="print firmware version and capabilities")
    mode.add_argument("--relay", choices=("on", "off", "state"),
                      help="energise (cut the load), release, or query relay 1")
    mode.add_argument("--boot-low", metavar="PIN", help="pull BOOT low for up to 15 seconds")
    mode.add_argument("--boot-release", metavar="PIN", help="release BOOT to input")
    parser.add_argument("--cycle-after", type=int, metavar="SECONDS",
                        help="request one cut after this many seconds of replay")
    parser.add_argument("--cycle-ms", type=int, metavar="MS",
                        help="cut length for --cycle/--cycle-after, 100–60000 ms (default: v1 5 s cut)")
    args = parser.parse_args(argv)
    if args.cycle_ms is not None and not (args.cycle or args.cycle_after is not None):
        parser.error("--cycle-ms requires --cycle or --cycle-after")
    if args.cycle_after is not None and (args.replay is None or args.cycle_after < 1):
        parser.error("--cycle-after requires --replay and a positive delay")
    try:
        payload = b""
        if args.replay is not None:
            with args.replay.open("rb") as clip:
                payload = clip.read(MAX_REPLAY + 1)
            if not 1 <= len(payload) <= MAX_REPLAY:
                parser.error(f"replay file must contain 1–{MAX_REPLAY} bytes")

        with UnoBench(args.port) as uno:
            if args.info:
                print(" ".join(f"{key}={value}" for key, value in uno.info().items()))
                return 0
            if args.relay:
                if args.relay != "state":
                    uno.relay(args.relay == "on")
                print("relay 1", "ON (load cut)" if uno.relay_state() else "OFF (load powered)")
                return 0
            if args.boot_low is not None:
                uno.boot_low(args.boot_low)
                print("Uno acknowledged BOOT low (15 s timeout)")
                return 0
            if args.boot_release is not None:
                uno.boot_release(args.boot_release)
                print("Uno acknowledged BOOT release")
                return 0
            started = next_replay = time.monotonic()
            cycle_at = started if args.cycle else (
                started + args.cycle_after if args.cycle_after is not None else None)
            cut_at = None
            while True:
                now = time.monotonic()
                if cycle_at is not None and now >= cycle_at:
                    uno.cycle(args.cycle_ms)
                    cut_at = time.monotonic()
                    cycle_at = None
                    print("Uno acknowledged relay cut", flush=True)
                if payload and now >= next_replay:
                    uno.write(payload)
                    next_replay = now + 1
                if cut_at is not None and uno.poll_restored():
                    print(f"Uno acknowledged relay restoration after {uno.restored_at - cut_at:.3f} s",
                          flush=True)
                    cut_at = None
                    if args.cycle:
                        return 0
                time.sleep(0.02)
    except KeyboardInterrupt:
        return 130
    except ModuleNotFoundError as error:
        if error.name != "serial":
            raise
        print("FAIL Uno bench requires pyserial (python -m pip install pyserial)", file=sys.stderr)
    except (OSError, ValueError) as error:
        print(f"FAIL {error}", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
