import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from uno_bench import UnoBench, main


class UnoBenchTest(unittest.TestCase):
    def test_forwarding_and_cycle_share_one_serial_connection(self):
        payload = bytes(range(256)) + b"\xc0CYCLE\xc0\xdb"
        replies = [b"UNO/1 READY\r\n", b"CUT\r\n", b"QUEUED\r\n",
                   b"RESTORED\r\n"] + [b"QUEUED\r\n"] * 4
        packets = []

        class Link:
            def __init__(self):
                self.closed = False

            def write(self, data):
                packets.append(data)
                return len(data)

            def readline(self, size):
                return replies.pop(0)

            def close(self):
                self.closed = True

        link = Link()
        with patch.dict(sys.modules, {"serial": SimpleNamespace(Serial=lambda *a, **kw: link)}):
            with patch("uno_bench.time.sleep"), UnoBench("COM4") as bench:
                bench.cycle()
                self.assertEqual(bench.write(payload), len(payload))
                self.assertTrue(bench.poll_restored())

        self.assertTrue(link.closed)
        self.assertEqual(packets[:2], [b"\xc0UNO/1\xc0", b"\xc0CYCLE\xc0"])
        decoded = bytearray()
        for packet in packets[2:]:
            self.assertTrue(packet.startswith(b"\xc0D"))
            self.assertTrue(packet.endswith(b"\xc0"))
            self.assertNotIn(0xc0, packet[1:-1])
            decoded.extend(packet[2:-1].replace(b"\xdb\xdc", b"\xc0").replace(b"\xdb\xdd", b"\xdb"))
        self.assertEqual(decoded, payload)
        self.assertFalse(replies)


class FakeLink:
    """Serial stand-in that honours readline's size limit like pyserial."""

    def __init__(self, replies):
        self.replies = list(replies)
        self.packets = []

    def write(self, data):
        self.packets.append(data)
        return len(data)

    def readline(self, size):
        return self.replies.pop(0)[:size]

    def close(self):
        pass


class BootTest(unittest.TestCase):
    def run_command(self, option, pin, reply):
        link = FakeLink([b"UNO/1 READY\r\n", reply])
        serial = SimpleNamespace(Serial=lambda *a, **kw: link)
        with patch.dict(sys.modules, {"serial": serial}), patch("uno_bench.time.sleep"), patch(
            "sys.stdout"
        ) as stdout, patch("sys.stderr"):
            result = main(["COM4", option, pin])
        return result, link.packets, stdout

    def test_boot_low_sends_only_out0(self):
        result, packets, _ = self.run_command("--boot-low", "d4", b"OK\r\n")
        self.assertEqual(result, 0)
        self.assertEqual(packets, [b"\xc0UNO/1\xc0", b"\xc0GPIO D4 OUT0\xc0"])

    def test_boot_release_sends_only_input(self):
        result, packets, _ = self.run_command("--boot-release", "4", b"OK\r\n")
        self.assertEqual(result, 0)
        self.assertEqual(packets, [b"\xc0UNO/1\xc0", b"\xc0GPIO 4 IN\xc0"])

    def test_boot_rejection_fails_without_acknowledgment(self):
        result, _, stdout = self.run_command("--boot-low", "7", b"ERR pin\r\n")
        self.assertEqual(result, 1)
        self.assertFalse(stdout.write.called)

    def test_boot_rejects_malformed_pin_without_sending_gpio(self):
        result, packets, _ = self.run_command("--boot-low", "4 OUT1", b"")
        self.assertEqual(result, 1)
        self.assertEqual(packets, [b"\xc0UNO/1\xc0"])


class InfoTest(unittest.TestCase):
    def open(self, link):
        serial = SimpleNamespace(Serial=lambda *a, **kw: link)
        with patch.dict(sys.modules, {"serial": serial}), patch("uno_bench.time.sleep"):
            return UnoBench("COM4").__enter__()

    def test_info_parses_fields(self):
        link = FakeLink([b"UNO/1 READY\r\n", b"INFO proto=2 fw=0.1.0 relays=1 port1=19200\r\n"])
        info = self.open(link).info()
        self.assertEqual(info, {"proto": "2", "fw": "0.1.0", "relays": "1", "port1": "19200"})
        self.assertEqual(link.packets[1], b"\xc0INFO\xc0")

    def test_relay_on_off_state(self):
        link = FakeLink([b"UNO/1 READY\r\n", b"OK\r\n", b"REL 1 ON\r\n", b"OK\r\n", b"REL 1 OFF\r\n"])
        bench = self.open(link)
        bench.relay(True)
        self.assertTrue(bench.relay_state())
        bench.relay(False)
        self.assertFalse(bench.relay_state())
        self.assertEqual(link.packets[1:], [b"\xc0REL 1 ON\xc0", b"\xc0REL 1?\xc0",
                                            b"\xc0REL 1 OFF\xc0", b"\xc0REL 1?\xc0"])

    def test_cycle_with_length_uses_rel_command(self):
        link = FakeLink([b"UNO/1 READY\r\n", b"CUT\r\n", b"RESTORED\r\n"])
        link.in_waiting = 1
        bench = self.open(link)
        bench.cycle(250)
        self.assertEqual(link.packets[1], b"\xc0REL 1 CYCLE 250\xc0")
        self.assertTrue(bench.poll_restored())
        with self.assertRaises(ValueError):
            bench.cycle(99)

    def test_info_on_v1_firmware_fails_clearly(self):
        link = FakeLink([b"UNO/1 READY\r\n", b"ERR\r\n"])
        with self.assertRaisesRegex(OSError, "v1 firmware"):
            self.open(link).info()
