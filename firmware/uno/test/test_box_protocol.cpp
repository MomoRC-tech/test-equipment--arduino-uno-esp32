// Native tests for box_protocol.h. Run from the repository root:
//   wsl g++ -std=c++17 -Wall -Wextra -Werror -o /tmp/box_test firmware/uno/test/test_box_protocol.cpp && wsl /tmp/box_test
#include <cstdio>
#include <string>
#include <vector>

#include "../box_protocol.h"

static int failures = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    if (!(cond)) {                                                     \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
      ++failures;                                                      \
    }                                                                  \
  } while (0)

struct FakeIo {
  std::vector<bool> relayStates;
  std::vector<unsigned> relayChannels;
  std::vector<uint8_t> fed;
  std::vector<std::string> replies;
  void relay(uint8_t channel, bool energised) {
    relayChannels.push_back(channel);
    relayStates.push_back(energised);
  }
  void feedWrite(uint8_t value) { fed.push_back(value); }
  void reply(const char *line) { replies.push_back(line); }
};

struct Bench {
  FakeIo io;
  BoxProtocol<FakeIo> box{io};
  unsigned long now = 0;

  Bench() { box.begin(); }

  // Same order as loop(): a pass either queues one port-1 byte or reads one USB byte.
  void send(const std::vector<uint8_t> &bytes) {
    size_t next = 0;
    while (next < bytes.size()) {
      if (!box.tick(now)) {
        box.receive(bytes[next++], now);
      }
    }
    drain();
  }
  void drain() {
    while (box.tick(now)) {
    }
  }
  void request(const std::string &body) {
    std::vector<uint8_t> packet{0xc0};
    for (unsigned char c : body) {
      if (c == 0xc0) {
        packet.insert(packet.end(), {0xdb, 0xdc});
      } else if (c == 0xdb) {
        packet.insert(packet.end(), {0xdb, 0xdd});
      } else {
        packet.push_back(c);
      }
    }
    packet.push_back(0xc0);
    send(packet);
  }
  std::string last() const { return io.replies.empty() ? "" : io.replies.back(); }
};

static void testRelayIdleAtStart() {
  Bench b;
  CHECK(b.io.relayStates == std::vector<bool>{false});
}

static void testCommandsNeedHandshake() {
  Bench b;
  b.request("DABC");
  b.request("CYCLE");
  CHECK((b.io.replies == std::vector<std::string>{"ERR", "ERR"}));
  CHECK(b.io.fed.empty());
  b.request("UNO/1");
  CHECK(b.last() == "UNO/1 READY");
}

static void testFeedForwardsAllByteValues() {
  Bench b;
  b.request("UNO/1");
  std::string payload;
  for (int i = 0; i < 64; ++i) {
    payload.push_back(static_cast<char>(i * 4 + 3));  // spread of byte values
  }
  payload[10] = static_cast<char>(0xc0);
  payload[11] = static_cast<char>(0xdb);
  b.request("D" + payload);
  CHECK(b.last() == "QUEUED");
  CHECK(std::string(b.io.fed.begin(), b.io.fed.end()) == payload);
}

static void testOversizeFrameRejected() {
  Bench b;
  b.request("UNO/1");
  b.request("D" + std::string(65, 'x'));
  CHECK(b.last() == "ERR");
  CHECK(b.io.fed.empty());
}

static void testBadEscapeRejected() {
  Bench b;
  b.request("UNO/1");
  b.send({0xc0, 'D', 'A', 0xdb, 0x01, 0xc0});
  CHECK(b.last() == "ERR");
  CHECK(b.io.fed.empty());
}

static void testBytesBeforeFirstEndIgnored() {
  Bench b;
  b.send({'x', 'y'});
  CHECK(b.io.replies.empty());
}

static void testCycleTiming() {
  Bench b;
  b.request("UNO/1");
  b.now = 1000;
  b.request("CYCLE");
  CHECK(b.last() == "CUT");
  CHECK(b.io.relayStates.back() == true);
  b.request("CYCLE");
  CHECK(b.last() == "BUSY");
  b.now = 5999;
  b.drain();
  CHECK(b.last() == "BUSY");
  b.now = 6000;
  b.box.tick(b.now);
  CHECK(b.last() == "RESTORED");
  CHECK(b.io.relayStates.back() == false);
  b.request("CYCLE");
  CHECK(b.last() == "CUT");
}

static void testCycleSurvivesMillisWrap() {
  Bench b;
  b.request("UNO/1");
  b.now = 0xffffffffUL - 1000;
  b.request("CYCLE");
  b.now = 3999;  // 5,000 ms later after the 32-bit wrap
  b.box.tick(b.now);
  CHECK(b.last() == "RESTORED");
}

static void testInfo() {
  Bench b;
  b.request("INFO");
  CHECK(b.last() == "ERR");
  b.request("UNO/1");
  b.request("INFO");
  CHECK(b.last() == "INFO proto=2 fw=0.1.0 relays=1 port1=19200");
}

static void testRelayOnOffAndQuery() {
  Bench b;
  b.request("REL 1 ON");
  CHECK(b.last() == "ERR");  // handshake first
  b.request("UNO/1");
  b.request("REL 1?");
  CHECK(b.last() == "REL 1 OFF");
  b.request("REL 1 ON");
  CHECK(b.last() == "OK");
  CHECK(b.io.relayStates.back() == true);
  CHECK(b.io.relayChannels.back() == 1u);
  b.request("REL 1?");
  CHECK(b.last() == "REL 1 ON");
  b.request("REL 1 CYCLE 500");
  CHECK(b.last() == "ERR on");
  b.request("CYCLE");
  CHECK(b.last() == "ERR on");
  b.request("REL 1 OFF");
  CHECK(b.last() == "OK");
  CHECK(b.io.relayStates.back() == false);
}

static void testRelayCycleWithLength() {
  Bench b;
  b.request("UNO/1");
  b.now = 100;
  b.request("REL 1 CYCLE 250");
  CHECK(b.last() == "CUT");
  b.request("REL 1?");
  CHECK(b.last() == "REL 1 ON");
  b.request("REL 1 OFF");
  CHECK(b.last() == "BUSY");
  b.request("CYCLE");
  CHECK(b.last() == "BUSY");
  b.now = 349;
  b.box.tick(b.now);
  CHECK(b.last() == "BUSY");
  b.now = 350;
  b.box.tick(b.now);
  CHECK(b.last() == "RESTORED");
  CHECK(b.io.relayStates.back() == false);
  b.request("REL 1?");
  CHECK(b.last() == "REL 1 OFF");
}

static void testRelayRejectsBadRequests() {
  Bench b;
  b.request("UNO/1");
  const char *syntax[] = {"REL", "REL ", "REL x ON", "REL 1", "REL 1 on", "REL 1 ONX",
                          "REL 1 CYCLE", "REL 1 CYCLE ", "REL 1 CYCLE 5x", "REL 1? ",
                          "REL 1  ON", "REL 1 OFF "};
  for (const char *request : syntax) {
    b.request(request);
    if (b.last() != "ERR") {
      std::printf("  request '%s' -> '%s'\n", request, b.last().c_str());
    }
    CHECK(b.last() == "ERR");
  }
  b.request("REL 0 ON");
  CHECK(b.last() == "ERR channel");
  b.request("REL 2 ON");
  CHECK(b.last() == "ERR channel");
  b.request("REL 1 CYCLE 99");
  CHECK(b.last() == "ERR ms");
  b.request("REL 1 CYCLE 60001");
  CHECK(b.last() == "ERR ms");
  b.request("REL 1 CYCLE 60000");
  CHECK(b.last() == "CUT");
  CHECK(b.io.relayStates == (std::vector<bool>{false, true}));
}

int main() {
  testRelayOnOffAndQuery();
  testRelayCycleWithLength();
  testRelayRejectsBadRequests();
  testInfo();
  testRelayIdleAtStart();
  testCommandsNeedHandshake();
  testFeedForwardsAllByteValues();
  testOversizeFrameRejected();
  testBadEscapeRejected();
  testBytesBeforeFirstEndIgnored();
  testCycleTiming();
  testCycleSurvivesMillisWrap();
  if (failures == 0) {
    std::printf("OK box_protocol\n");
  }
  return failures == 0 ? 0 : 1;
}
