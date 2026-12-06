#include <AltSoftSerial.h>

#include "box_protocol.h"

constexpr uint8_t relayPins[] = {7};  // channel 1 = D7; relay 2 (later) = D5
// Relay module jumper on H: high-level trigger. A floating input leaves it off.
constexpr uint8_t relayActive = HIGH;
constexpr uint8_t relayIdle = relayActive == HIGH ? LOW : HIGH;

AltSoftSerial feed;  // Uno TX on D9, RX on D8

struct UnoIo {
  void relay(uint8_t channel, bool energised) {
    digitalWrite(relayPins[channel - 1], energised ? relayActive : relayIdle);
  }
  // If the AltSoftSerial queue is full, each write waits for at most one
  // byte time; the relay timer is checked again before the next byte.
  void feedWrite(uint8_t value) { feed.write(value); }
  void reply(const char *line) { Serial.println(line); }
  void gpioMode(uint8_t pin, GpioMode mode) {
    switch (mode) {
      case GpioMode::Input:
        pinMode(pin, INPUT);
        break;
      case GpioMode::Pullup:
        pinMode(pin, INPUT_PULLUP);
        break;
      case GpioMode::OutputLow:
      case GpioMode::OutputHigh:
        digitalWrite(pin, mode == GpioMode::OutputLow ? LOW : HIGH);
        pinMode(pin, OUTPUT);
        break;
    }
  }
  bool gpioRead(uint8_t pin) { return digitalRead(pin) == HIGH; }
};

UnoIo io;
BoxProtocol<UnoIo> box(io);
static_assert(sizeof(relayPins) == BoxProtocol<UnoIo>::relayCount, "one pin per relay");

void setup() {
  box.begin();  // Set the idle level before the pins become outputs
  for (uint8_t pin : relayPins) {
    pinMode(pin, OUTPUT);
  }
  feed.begin(19200);
  Serial.begin(115200);
}

void loop() {
  if (!box.tick(millis()) && Serial.available()) {
    box.receive(Serial.read(), millis());
  }
}
