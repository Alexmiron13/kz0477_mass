#include "sensors.h"
#include "pins.h"
#include <Arduino.h>

static bool     g_blocked[SENS_COUNT];
static uint32_t g_last_pulse_ms[SENS_COUNT];

void sensorsInit() {
  for (uint8_t i = 0; i < SENS_COUNT; i++) {
    uint16_t raw = sensorsReadRaw((SensorId)i);
    g_blocked[i]        = (raw > 500);   // стартовое состояние по границе
    g_last_pulse_ms[i]  = millis();
  }
}

uint16_t sensorsReadRaw(SensorId id) {
  return analogRead(id == SENS_FEET ? PIN_SENS_FEET : PIN_SENS_CALVES);
}

void sensorsUpdate() {
  for (uint8_t i = 0; i < SENS_COUNT; i++) {
    uint16_t raw = sensorsReadRaw((SensorId)i);
    bool was = g_blocked[i];
    bool now = was;

    if (was) { if (raw < SENS_THRESH_LOW)  now = false; }
    else     { if (raw > SENS_THRESH_HIGH) now = true;  }

    if (now != was) {
      g_blocked[i]       = now;
      g_last_pulse_ms[i] = millis();
    }
  }
}

bool sensorsIsBlocked(SensorId id) { return  g_blocked[id]; }
bool sensorsIsOpen   (SensorId id) { return !g_blocked[id]; }

uint32_t sensorsLastPulseAgeMs(SensorId id) {
  return millis() - g_last_pulse_ms[id];
}

void sensorsResetStall(SensorId id) {
  g_last_pulse_ms[id] = millis();
}