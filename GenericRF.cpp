#include "GenericRF.h"

static volatile uint32_t rawLast = 0;
static volatile uint16_t rawCount = 0;
static volatile bool rawStarted = false;
static volatile int32_t rawPulses[512];
static uint8_t rawPin;
static int32_t rawPending = 0;
static int32_t rawGlitch = 0;
static uint32_t rawDeadline;
static portMUX_TYPE rawMux = portMUX_INITIALIZER_UNLOCKED;
static void IRAM_ATTR rawEdge() {
  const uint32_t now = micros();
  const bool high = digitalRead(rawPin);
  portENTER_CRITICAL_ISR(&rawMux);
  if(rawStarted && rawCount < 512) {
    uint32_t dt = now - rawLast;
    if(dt <= 1000000) {
      int32_t pulse = high ? -(int32_t)dt : (int32_t)dt;
      if(dt < 150) rawGlitch += dt;
      else {
        if(rawPending && ((rawPending > 0) == (pulse > 0))) {
          rawPending += pulse + (pulse > 0 ? rawGlitch : -rawGlitch);
        } else {
          if(rawPending) rawPulses[rawCount++] = rawPending;
          rawPending = pulse;
        }
        rawGlitch = 0;
      }
    } else { rawPending = 0; rawGlitch = 0; }
  }
  rawLast = now;
  rawStarted = true;
  portEXIT_CRITICAL_ISR(&rawMux);
}

void GenericRF::startCapture(uint8_t pin, int interruptPin) {
  rawPin = pin;
  rawCount = 0;
  rawPending = 0;
  rawGlitch = 0;
  rawStarted = false;
  rawDeadline = millis() + 5000;
  attachInterrupt(interruptPin, rawEdge, CHANGE);
}
uint16_t GenericRF::result(int32_t *out, uint16_t capacity) {
  portENTER_CRITICAL(&rawMux);
  uint16_t count = rawCount < capacity ? rawCount : capacity;
  for(uint16_t i = 0; i < count; i++) out[i] = rawPulses[i];
  portEXIT_CRITICAL(&rawMux);
  return count;
}
bool GenericRF::captureReady() {
  bool ready;
  portENTER_CRITICAL(&rawMux);
  ready = rawCount >= 512 || (rawCount >= 12 && (uint32_t)(micros() - rawLast) > 20000);
  if(!ready && rawStarted && (uint32_t)(micros() - rawLast) > 20000) {
    rawCount = 0;
    rawPending = 0;
    rawGlitch = 0;
    rawStarted = false;
  }
  portEXIT_CRITICAL(&rawMux);
  return ready || (int32_t)(millis() - rawDeadline) >= 0;
}
void GenericRF::logResult() {
    portENTER_CRITICAL(&rawMux);
    uint16_t count = rawCount;
    portEXIT_CRITICAL(&rawMux);
    Serial.printf("RAW: %u pulses%s\n", count, count == 512 ? " (buffer full)" : "");
    for(uint16_t i = 0; i < count; i++) {
      Serial.print((int32_t)rawPulses[i]);
      Serial.print(i + 1 == count ? '\n' : ',');
    }
}
void GenericRF::send24(uint8_t pin, uint32_t code, uint8_t repeats) {
  for(uint8_t r = 0; r < repeats; r++) {
    for(int8_t i = 23; i >= 0; i--) {
      bool one = (code >> i) & 1;
      digitalWrite(pin, HIGH); delayMicroseconds(one ? 1225 : 425);
      digitalWrite(pin, LOW); delayMicroseconds(one ? 375 : 1180);
    }
    digitalWrite(pin, HIGH); delayMicroseconds(425);
    digitalWrite(pin, LOW); delayMicroseconds(12000);
    yield();
  }
}
