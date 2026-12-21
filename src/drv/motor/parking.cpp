#include "parking.h"
#include "motors.h"
#include "sensors.h"
#include <Arduino.h>

static bool          g_active   = false;
static uint8_t       g_mask     = 0;
static uint32_t      g_start_ms = 0;
static uint32_t      g_timeout  = 0;
static bool          g_timedout = false;
static ParkingDoneFn g_cb       = nullptr;

static const uint8_t PARKING_DUTY = 77;   // 30% — "медленно и тихо"; при малом моменте увеличить

void parkingInit() { g_active = false; }

bool parkingStart(uint8_t mask, uint32_t timeout_ms, ParkingDoneFn cb) {
  if (g_active) return false;
  g_mask     = mask;
  g_start_ms = millis();
  g_timeout  = timeout_ms;
  g_timedout = false;
  g_cb       = cb;
  g_active   = true;

  if (mask & MOTOR_MASK_FEET)   { motorsSetDuty(MOTOR_FEET,   PARKING_DUTY); sensorsResetStall(SENS_FEET); }
  if (mask & MOTOR_MASK_CALVES) { motorsSetDuty(MOTOR_CALVES, PARKING_DUTY); sensorsResetStall(SENS_CALVES); }
  return true;
}

void parkingUpdate() {
  if (!g_active) return;

  if (millis() - g_start_ms > g_timeout) g_timedout = true;

  bool any_left = false;

  if (g_mask & MOTOR_MASK_FEET) {
    if (sensorsIsOpen(SENS_FEET)) {
      motorsSetDuty(MOTOR_FEET, 0);
      g_mask &= ~MOTOR_MASK_FEET;
    } else if (g_timedout) {
      motorsSetDuty(MOTOR_FEET, 0);
      g_mask &= ~MOTOR_MASK_FEET;
    } else {
      any_left = true;
    }
  }

  if (g_mask & MOTOR_MASK_CALVES) {
    if (sensorsIsOpen(SENS_CALVES)) {
      motorsSetDuty(MOTOR_CALVES, 0);
      g_mask &= ~MOTOR_MASK_CALVES;
    } else if (g_timedout) {
      motorsSetDuty(MOTOR_CALVES, 0);
      g_mask &= ~MOTOR_MASK_CALVES;
    } else {
      any_left = true;
    }
  }

  if (!any_left || g_mask == 0) {
    g_active = false;
    if (g_cb) g_cb(!g_timedout);
  }
}

bool parkingIsActive() { return g_active; }

void parkingAbort() {
  motorsStopAll();
  g_active = false;
  g_mask   = 0;
}