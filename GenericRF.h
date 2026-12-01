#pragma once
#include <Arduino.h>
namespace GenericRF {
  void startCapture(uint8_t pin, int interruptPin);
  bool captureReady();
  uint16_t result(int32_t *out, uint16_t capacity);
  void logResult();
  void send24(uint8_t pin, uint32_t code, uint8_t repeats);
}
