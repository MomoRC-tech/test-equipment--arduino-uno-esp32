// USB protocol core of the test box Uno. Plain C++ without Arduino headers,
// so the same code runs in the sketch and in the native tests (test/).
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Io must provide:
//   void relay(uint8_t channel, bool energised);   relay coil, channel 1..relayCount
//   void feedWrite(uint8_t value);   queue one byte for RS-232 port 1
//   void reply(const char *line);    send one CR/LF-terminated line to the PC
//   void gpioMode(uint8_t pin, GpioMode mode);   set one free pin's mode
//   bool gpioRead(uint8_t pin);      read the level at a free pin
enum class GpioMode : uint8_t { Input, Pullup, OutputLow, OutputHigh };

template <class Io>
class BoxProtocol {
 public:
  static constexpr const char *firmwareVersion = "0.2.1";
  static constexpr uint8_t protocolVersion = 2;
  static constexpr uint8_t relayCount = 1;
  static constexpr unsigned long cutMs = 5000;  // v1 CYCLE
  static constexpr unsigned long minCycleMs = 100;
  static constexpr unsigned long maxCycleMs = 60000;
  static constexpr uint8_t endByte = 0xc0;
  static constexpr uint8_t escapeByte = 0xdb;

  explicit BoxProtocol(Io &io) : io_(io) {}

  void begin() {
    for (uint8_t channel = 1; channel <= relayCount; ++channel) {
      io_.relay(channel, false);
    }
    for (auto &gpio : gpios_) {
      gpio.holdingLow = false;
      io_.gpioMode(gpio.pin, GpioMode::Input);
    }
  }

  // Call once per loop. Returns true if a port-1 byte was queued; the
  // caller then reads no USB byte in this loop pass.
  bool tick(unsigned long now) {
    for (auto &gpio : gpios_) {
      if (gpio.holdingLow && static_cast<uint32_t>(now) - gpio.lowSince >= gpioHoldMs) {
        io_.gpioMode(gpio.pin, GpioMode::Input);
        gpio.holdingLow = false;
      }
    }
    for (uint8_t i = 0; i < relayCount; ++i) {
      Relay &relay = relays_[i];
      if (relay.cycling && now - relay.cutStarted >= relay.cutLength) {
        relay.cycling = relay.energised = false;
        io_.relay(i + 1, false);
        replyChannel("RESTORED", i + 1);
      }
    }
    if (feedOffset_ < feedEnd_) {
      io_.feedWrite(frame_[feedOffset_++]);
      if (feedOffset_ == feedEnd_) {
        io_.reply("QUEUED");
      }
      return true;
    }
    return false;
  }

  void receive(uint8_t value, unsigned long now) {
    if (value == endByte) {
      if (invalid_ || escaped_) {
        io_.reply("ERR");
      } else if (frameSize_ != 0) {
        handleFrame(now);
      }
      receiving_ = true;
      escaped_ = invalid_ = false;
      frameSize_ = 0;
      return;
    }
    if (!receiving_ || invalid_) {
      return;
    }
    if (escaped_) {
      escaped_ = false;
      if (value == 0xdc) {
        value = endByte;
      } else if (value == 0xdd) {
        value = escapeByte;
      } else {
        invalid_ = true;
        return;
      }
    } else if (value == escapeByte) {
      escaped_ = true;
      return;
    }
    if (frameSize_ == sizeof(frame_)) {
      invalid_ = true;
      return;
    }
    frame_[frameSize_++] = value;
  }

 private:
  static constexpr uint8_t bootPin = 3;
  static constexpr uint8_t resetPin = 4;
  static constexpr uint32_t gpioHoldMs = 15000;

  struct Gpio {
    constexpr Gpio(uint8_t pin) : pin(pin) {}

    uint8_t pin;
    bool holdingLow = false;
    uint32_t lowSince = 0;
  };

  struct Relay {
    bool energised = false;
    bool cycling = false;
    unsigned long cutStarted = 0;
    unsigned long cutLength = 0;
  };

  // Channel 1 keeps the v1 replies (CUT, RESTORED); others name the channel.
  void replyChannel(const char *word, uint8_t channel) {
    if (channel == 1) {
      io_.reply(word);
      return;
    }
    char line[16];
    snprintf(line, sizeof(line), "%s %u", word, static_cast<unsigned>(channel));
    io_.reply(line);
  }

  void startCycle(uint8_t channel, unsigned long length, unsigned long now) {
    Relay &relay = relays_[channel - 1];
    if (relay.cycling) {
      io_.reply("BUSY");
      return;
    }
    if (relay.energised) {
      io_.reply("ERR on");
      return;
    }
    relay.energised = relay.cycling = true;
    relay.cutStarted = now;
    relay.cutLength = length;
    io_.relay(channel, true);
    replyChannel("CUT", channel);
  }

  // Minimal text parsing over the current frame.
  bool word(uint8_t &pos, const char *text) const {
    size_t length = strlen(text);
    if (pos + length > frameSize_ || memcmp(frame_ + pos, text, length) != 0) {
      return false;
    }
    pos += length;
    return true;
  }

  bool number(uint8_t &pos, unsigned long &value) const {
    uint8_t digits = 0;
    value = 0;
    while (pos < frameSize_ && frame_[pos] >= '0' && frame_[pos] <= '9' && digits < 9) {
      value = value * 10 + (frame_[pos++] - '0');
      ++digits;
    }
    return digits > 0;
  }

  void handleRelay(unsigned long now) {
    uint8_t pos = 4;  // after "REL "
    unsigned long channel = 0;
    if (!number(pos, channel)) {
      io_.reply("ERR");
      return;
    }
    if (channel < 1 || channel > relayCount) {
      io_.reply("ERR channel");
      return;
    }
    Relay &relay = relays_[channel - 1];
    if (word(pos, "?") && pos == frameSize_) {
      char line[16];
      snprintf(line, sizeof(line), "REL %u %s", static_cast<unsigned>(channel),
               relay.energised ? "ON" : "OFF");
      io_.reply(line);
      return;
    }
    if (!word(pos, " ")) {
      io_.reply("ERR");
      return;
    }
    unsigned long length = 0;
    bool on = word(pos, "ON");
    bool off = !on && word(pos, "OFF");
    bool cycle = !on && !off && word(pos, "CYCLE ") && number(pos, length);
    if (pos != frameSize_ || !(on || off || cycle)) {
      io_.reply("ERR");
    } else if (cycle) {
      if (length < minCycleMs || length > maxCycleMs) {
        io_.reply("ERR ms");
      } else {
        startCycle(channel, length, now);
      }
    } else if (relay.cycling) {
      io_.reply("BUSY");
    } else {
      relay.energised = on;
      io_.relay(channel, on);
      io_.reply("OK");
    }
  }

  bool is(const char *command) const {
    size_t length = strlen(command);
    return frameSize_ == length && memcmp(frame_, command, length) == 0;
  }

  void handleGpio(uint32_t now) {
    uint8_t pos = 5;  // after "GPIO "
    const bool analog = word(pos, "A");
    if (!analog) {
      word(pos, "D");  // Bare numbers use the Uno digital pin numbers.
    }
    unsigned long pin = 0;
    if (!number(pos, pin)) {
      io_.reply("ERR");
      return;
    }
    if (analog) {
      if (pin > 5) {
        io_.reply("ERR pin");
        return;
      }
      pin += 14;
    }
    for (auto &gpio : gpios_) {
      if (pin == gpio.pin) {
        handleFreeGpio(gpio, pos, now);
        return;
      }
    }
    io_.reply("ERR pin");
  }

  void handleFreeGpio(Gpio &gpio, uint8_t pos, uint32_t now) {
    if (tail(pos, "?")) {
      char line[16];
      snprintf(line, sizeof(line), "GPIO %u %u", static_cast<unsigned>(gpio.pin),
               static_cast<unsigned>(io_.gpioRead(gpio.pin)));
      io_.reply(line);
      return;
    }

    GpioMode mode;
    if (tail(pos, " IN")) {
      mode = GpioMode::Input;
    } else if (tail(pos, " PULLUP")) {
      mode = GpioMode::Pullup;
    } else if (tail(pos, " OUT0")) {
      mode = GpioMode::OutputLow;
    } else if (tail(pos, " OUT1")) {
      mode = GpioMode::OutputHigh;
    } else {
      io_.reply("ERR");
      return;
    }
    if ((gpio.pin == bootPin || gpio.pin == resetPin) &&
        (mode == GpioMode::Pullup || mode == GpioMode::OutputHigh)) {
      io_.reply("ERR mode");
      return;
    }
    io_.gpioMode(gpio.pin, mode);
    gpio.holdingLow = mode == GpioMode::OutputLow;
    gpio.lowSince = now;
    io_.reply("OK");
  }

  bool tail(uint8_t pos, const char *text) const {
    return word(pos, text) && pos == frameSize_;
  }

  void handleFrame(unsigned long now) {
    if (is("UNO/1")) {
      ready_ = true;
      io_.reply("UNO/1 READY");
    } else if (ready_ && frameSize_ > 1 && frame_[0] == 'D') {
      feedOffset_ = 1;
      feedEnd_ = frameSize_;
    } else if (ready_ && is("INFO")) {
      char line[64];
      snprintf(line, sizeof(line), "INFO proto=%u fw=%s relays=%u port1=%lu",
               static_cast<unsigned>(protocolVersion), firmwareVersion,
               static_cast<unsigned>(relayCount), port1Baud_);
      io_.reply(line);
    } else if (ready_ && is("CYCLE")) {
      startCycle(1, cutMs, now);
    } else if (ready_ && frameSize_ > 4 && memcmp(frame_, "REL ", 4) == 0) {
      handleRelay(now);
    } else if (ready_ && frameSize_ > 5 && memcmp(frame_, "GPIO ", 5) == 0) {
      handleGpio(now);
    } else {
      io_.reply("ERR");
    }
  }

  Io &io_;
  uint8_t frame_[65];  // Type byte and up to 64 payload bytes
  uint8_t frameSize_ = 0;
  uint8_t feedOffset_ = 0;
  uint8_t feedEnd_ = 0;
  bool receiving_ = false;
  bool escaped_ = false;
  bool invalid_ = false;
  bool ready_ = false;
  Relay relays_[relayCount];
  // D0/D1 USB serial, D5/D7 relays, D6 planned EN, D8/D9 RS-232, A4/A5 I2C.
  Gpio gpios_[11] = {2, bootPin, resetPin, 10, 11, 12, 13, 14, 15, 16, 17};
  unsigned long port1Baud_ = 19200;
};
