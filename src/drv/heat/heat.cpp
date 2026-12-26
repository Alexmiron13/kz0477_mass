#include "heat.h"
#include "pins.h"
#include "display.h"
#include <Arduino.h>

#ifndef HEAT_STANDBY_TIMER_MS
#define HEAT_STANDBY_TIMER_MS   300000UL   // 5 мин
#endif

static bool     g_on        = false;
static bool     g_timer_act = false;
static uint32_t g_timer_ms  = 0;
static bool     g_in_pause  = false;
static bool     g_was_on    = false;
static bool g_program_active = false;

void heatInit() {
  pinMode(PIN_HEAT_CTRL, OUTPUT);
  digitalWrite(PIN_HEAT_CTRL, LOW);
  g_on        = false;
  g_timer_act = false;
  g_in_pause  = false;
  g_was_on    = false;
  displaySetHeat(false);
}

static void heatApply() {
  digitalWrite(PIN_HEAT_CTRL, g_on ? HIGH : LOW);
  displaySetHeat(g_on);
}

void heatSet(bool on) {
  g_on = on;
  g_timer_act = false;
  heatApply();
}

bool heatIsOn() { return g_on; }

void heatToggle() {
  if (g_in_pause) return;
  if (!g_on) {
    g_on        = true;
    g_timer_act = !g_program_active;   // 5-мин таймер только вне программы
    g_timer_ms  = millis();
    heatApply();
  } else {
    g_on        = false;
    g_timer_act = false;
    heatApply();
  }
}

void heatUpdate() {
  if (g_timer_act && g_on) {
    if (millis() - g_timer_ms >= HEAT_STANDBY_TIMER_MS) {
      g_on        = false;
      g_timer_act = false;
      heatApply();
    }
  }
}

uint32_t heatRemainingMs() {
  if (!g_timer_act) return 0;
  uint32_t elapsed = millis() - g_timer_ms;
  return (elapsed >= HEAT_STANDBY_TIMER_MS) ? 0 : (HEAT_STANDBY_TIMER_MS - elapsed);
}

// --- Для Шага 5 (FSM) ---
void heatOnProgramStart() { g_timer_act = false; }

void heatForceOff() {
  g_on = false; g_timer_act = false;
  heatApply();
}

void heatOnPause() {
  g_was_on = g_on;
  g_in_pause = true;
  if (g_on) { g_on = false; g_timer_act = false; heatApply(); }
}

void heatOnResume() {
  g_in_pause = false;
  if (g_was_on) { g_on = true; g_timer_act = false; heatApply(); }
  g_was_on = false;
}

void heatClearPause() {
  g_in_pause = false;
  g_was_on   = false;
}

void heatSetProgramActive(bool active) { g_program_active = active; }

