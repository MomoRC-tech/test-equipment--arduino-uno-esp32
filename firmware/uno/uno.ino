#include <AltSoftSerial.h>

#include "box_protocol.h"

constexpr uint8_t relayPin = 7;
// Relay module jumper on H: high-level trigger. A floating input leaves it off.
constexpr uint8_t relayActive = HIGH;
constexpr uint8_t relayIdle = relayActive == HIGH ? LOW : HIGH;

AltSoftSerial feed;  // Uno TX on D9, RX on D8

struct UnoIo {
  void relay(bool energised) { digitalWrite(relayPin, energised ? relayActive : relayIdle); }
  // If the AltSoftSerial queue is full, each write waits for at most one
  // byte time; the relay timer is checked again before the next byte.
  void feedWrite(uint8_t value) { feed.write(value); }
  void reply(const char *line) { Serial.println(line); }
};

UnoIo io;
BoxProtocol<UnoIo> box(io);

void setup() {
  box.begin();  // Set the idle level before the pin becomes an output
  pinMode(relayPin, OUTPUT);
  feed.begin(19200);
  Serial.begin(115200);
}

void loop() {
  if (!box.tick(millis()) && Serial.available()) {
    box.receive(Serial.read(), millis());
  }
}
