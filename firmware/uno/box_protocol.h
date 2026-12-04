// USB protocol core of the test box Uno. Plain C++ without Arduino headers,
// so the same code runs in the sketch and in the native tests (test/).
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Io must provide:
//   void relay(bool energised);      relay 1 coil
//   void feedWrite(uint8_t value);   queue one byte for RS-232 port 1
//   void reply(const char *line);    send one CR/LF-terminated line to the PC
template <class Io>
class BoxProtocol {
 public:
  static constexpr const char *firmwareVersion = "0.1.0";
  static constexpr uint8_t protocolVersion = 2;
  static constexpr uint8_t relayCount = 1;
  static constexpr unsigned long cutMs = 5000;
  static constexpr uint8_t endByte = 0xc0;
  static constexpr uint8_t escapeByte = 0xdb;

  explicit BoxProtocol(Io &io) : io_(io) {}

  void begin() { io_.relay(false); }

  // Call once per loop. Returns true if a port-1 byte was queued; the
  // caller then reads no USB byte in this loop pass.
  bool tick(unsigned long now) {
    if (cycling_ && now - cutStarted_ >= cutMs) {
      io_.relay(false);
      cycling_ = false;
      io_.reply("RESTORED");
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
  bool is(const char *command) const {
    size_t length = strlen(command);
    return frameSize_ == length && memcmp(frame_, command, length) == 0;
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
      if (cycling_) {
        io_.reply("BUSY");
        return;
      }
      io_.relay(true);
      cutStarted_ = now;
      cycling_ = true;
      io_.reply("CUT");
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
  bool cycling_ = false;
  unsigned long cutStarted_ = 0;
  unsigned long port1Baud_ = 19200;
};
