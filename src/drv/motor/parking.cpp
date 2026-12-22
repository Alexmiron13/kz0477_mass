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

static bool          g_seen_blocked[MOTOR_COUNT];
static bool          g_done[MOTOR_COUNT];

static const uint8_t PARKING_DUTY = 196;   // 77%

void parkingInit() { g_active = false; }

bool parkingStart(uint8_t mask, uint32_t timeout_ms, ParkingDoneFn cb) {
  if (g_active) return false;
  if (mask == 0) return false;
  g_mask     = mask;
  g_start_ms = millis();
  g_timeout  = timeout_ms;
  g_timedout = false;
  g_cb       = cb;
  g_active   = true;

  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    g_seen_blocked[i] = false;
    g_done[i]         = false;
  }

  if (mask & MOTOR_MASK_FEET) {
    motorsSetDuty(MOTOR_FEET, PARKING_DUTY);
    sensorsResetStall(SENS_FEET);
  }
  if (mask & MOTOR_MASK_CALVES) {
    motorsSetDuty(MOTOR_CALVES, PARKING_DUTY);
    sensorsResetStall(SENS_CALVES);
  }
  return true;
}

void parkingUpdate() {
  if (!g_active) return;

  if (millis() - g_start_ms > g_timeout) g_timedout = true;

  bool any_left = false;

  // FEET
  if ((g_mask & MOTOR_MASK_FEET) && !g_done[MOTOR_FEET]) {
    if (sensorsIsBlocked(SENS_FEET)) g_seen_blocked[MOTOR_FEET] = true;
    if (g_seen_blocked[MOTOR_FEET] && sensorsIsOpen(SENS_FEET)) {
      motorsSetDuty(MOTOR_FEET, 0);
      g_done[MOTOR_FEET] = true;
    } else if (g_timedout) {
      motorsSetDuty(MOTOR_FEET, 0);
      g_done[MOTOR_FEET] = true;
    } else {
      any_left = true;
    }
  }

  // CALVES
  if ((g_mask & MOTOR_MASK_CALVES) && !g_done[MOTOR_CALVES]) {
    if (sensorsIsBlocked(SENS_CALVES)) g_seen_blocked[MOTOR_CALVES] = true;
    if (g_seen_blocked[MOTOR_CALVES] && sensorsIsOpen(SENS_CALVES)) {
      motorsSetDuty(MOTOR_CALVES, 0);
      g_done[MOTOR_CALVES] = true;
    } else if (g_timedout) {
      motorsSetDuty(MOTOR_CALVES, 0);
      g_done[MOTOR_CALVES] = true;
    } else {
      any_left = true;
    }
  }

  if (!any_left) {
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