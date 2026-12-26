#include "fsm.h"
#include "pins.h"
#include "display.h"
#include "buzzer.h"
#include "seg_tables.h"
#include "buttons.h"
#include "motors.h"
#include "sensors.h"
#include "parking.h"
#include "heat.h"
#include "programs.h"
#include <Arduino.h>

#ifndef TIMER_MINUTE_MS
  #ifdef TEST_FAST_TIMER
    #define TIMER_MINUTE_MS 6000UL
  #else
    #define TIMER_MINUTE_MS 60000UL
  #endif
#endif

#ifndef STALL_TIMEOUT_MS
  #define STALL_TIMEOUT_MS 3000UL
#endif

#ifndef PARKING_TIMEOUT_MS
  #define PARKING_TIMEOUT_MS 8000UL
#endif

#ifndef PROGRAM_DURATION_MIN
  #define PROGRAM_DURATION_MIN 30          // ← длительность программы, минут
#endif

// Fallback-определения букв «PU» для TIME-индикатора
#ifndef TIME_CHAR_P
  #define TIME_CHAR_P 0x3D   // A,B,E,F,G
#endif
#ifndef TIME_CHAR_U
  #define TIME_CHAR_U 0xBA   // B,C,D,E,F
#endif

// Период переключения в PAUSED: «PU» <-> оставшееся время
#ifndef PAUSE_TOGGLE_MS
  #define PAUSE_TOGGLE_MS 2000UL
#endif

static FsmState     g_state = FSM_STANDBY;
static PatternMode  g_mode  = PM_AUTO;
static ManualMotor  g_manual_motor = MM_CALF;
static PatternId    g_pattern = PAT_P1;

static uint16_t g_sec_left = PROGRAM_DURATION_MIN * 60UL;
static uint32_t g_last_sec_ms      = 0;
static uint32_t g_pause_started_ms = 0;

struct PatState { uint8_t step; uint32_t start_ms; };
static PatState g_pat[MOTOR_COUNT];

struct StallState { bool positive; uint32_t since_ms; };
static StallState g_stall[MOTOR_COUNT];

static void drainButtons();
static void handleParkingToPause();
static void handleParkingToStop();
static void onParkedForPause(bool ok);
static void onParkedForStop(bool ok);

// ---------- helpers ----------
static bool motorIsActive(MotorId m) {
  if (g_mode == PM_AUTO) return true;
  if (g_manual_motor == MM_CALF) return m == MOTOR_CALVES;
  return m == MOTOR_FEET;
}

static void applyPattern() {
  uint8_t cnt = 0;
  const PatternStep* steps = programsGetSteps(g_pattern, &cnt);
  if (!steps || cnt == 0) return;

  uint32_t now = millis();
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    if (!motorIsActive((MotorId)i)) { motorsSetDuty((MotorId)i, 0); continue; }
    if (now - g_pat[i].start_ms >= steps[g_pat[i].step].dur_ms) {
      g_pat[i].step++;
      if (g_pat[i].step >= cnt) g_pat[i].step = 0;
      g_pat[i].start_ms = now;
    }
    motorsSetDuty((MotorId)i, steps[g_pat[i].step].duty_pct * 255 / 100);
  }
}

static void resetPatterns() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    g_pat[i].step = 0;
    g_pat[i].start_ms = now;
    g_stall[i].positive = false;
    g_stall[i].since_ms = now;
  }
}

static void displayUpdate() {
  if (g_state == FSM_ERROR) {
    displaySetTimeNum(0);
    displaySetMode(MODE_IDX_E, MODE_IDX_r);
    displaySetLeds(0);
    return;
  }

  // --- TIME ---
  if (g_state == FSM_STANDBY) {
    displaySetTimeNum(PROGRAM_DURATION_MIN);
  } else if (g_state == FSM_PAUSED) {
    uint32_t paused_for = millis() - g_pause_started_ms;
    bool show_time = ((paused_for / PAUSE_TOGGLE_MS) & 1) != 0;
    if (show_time) {
      uint8_t mins = g_sec_left / 60;
      if (mins == 0) mins = 1;
      displaySetTimeNum(mins);
    } else {
      displaySetTimeBytes(TIME_CHAR_P, TIME_CHAR_U);   // "PU"
    }
  } else {
    uint8_t mins = g_sec_left / 60;
    if (mins == 0 && g_state == FSM_RUNNING) mins = 1;
    displaySetTimeNum(mins);
  }

  // --- MODE ---
  displaySetMode(MODE_IDX_P, (uint8_t)(g_pattern + 1));

  // --- LEDs ---
  uint8_t mask = 0;
  if (g_mode == PM_AUTO) {
    mask |= LED_BIT_AUTO | LED_BIT_FOOT_CALF;
  } else {
    mask |= (g_manual_motor == MM_CALF) ? LED_BIT_CALF : LED_BIT_FOOT;
  }
  displaySetLeds(mask);
}

// ---------- parking callbacks ----------
static void onParkedForPause(bool ok) {
  (void)ok;
  g_state = FSM_PAUSED;
  g_pause_started_ms = millis();   // старт цикла «PU» <-> время
}

static void onParkedForStop(bool ok) {
  (void)ok;
  g_state = FSM_STANDBY;
  g_sec_left = PROGRAM_DURATION_MIN * 60UL;
  heatSetProgramActive(false);
  heatClearPause();              // ← NEW: на всякий случай
}

// ---------- transitions ----------
static void enterRunning() {
  g_state = FSM_RUNNING;
  g_last_sec_ms = millis();
  resetPatterns();
  applyPattern();
  heatSetProgramActive(true);
  heatClearPause();              // ← NEW: не наследуем «паузу» с прошлой сессии
}

static void enterParkingToPause() {
  g_state = FSM_PARKING_TO_PAUSE;
  heatOnPause();
  motorsStopAll();
  heatSetProgramActive(false);
  parkingStart(MOTOR_MASK_BOTH, PARKING_TIMEOUT_MS, onParkedForPause);
}

static void enterParkingToStop() {
  g_state = FSM_PARKING_TO_STOP;
  heatForceOff();
  motorsStopAll();
  buzzerSoundStop();
  parkingStart(MOTOR_MASK_BOTH, PARKING_TIMEOUT_MS, onParkedForStop);
}

static void enterStandbyFromPaused() {
  g_state = FSM_STANDBY;
  g_sec_left = PROGRAM_DURATION_MIN * 60UL;
  buzzerSoundStop();
  heatSetProgramActive(false);
  heatClearPause();              // ← NEW: сбрасываем залипший g_in_pause
}

static void enterError() {
  g_state = FSM_ERROR;
  motorsStopAll();
  heatForceOff();
  buzzerSoundError();
  heatSetProgramActive(false);
}

// ---------- button handlers ----------
static void handleStandby() {
  ButtonEvent ev = buttonsPoll(BTN_POWER);
  if (ev == BTN_EV_SHORT) {
    parkingAbort();
    heatOnProgramStart();
    buzzerSoundStart();
    enterRunning();
    return;
  }

  if (buttonsPoll(BTN_HEATING) == BTN_EV_SHORT) {
    buzzerSoundButton();
    heatToggle();
  }

  if (buttonsPoll(BTN_MANUAL) == BTN_EV_SHORT) {
    buzzerSoundButton();
    if (g_mode == PM_AUTO) {
      g_mode = PM_MANUAL;
      g_manual_motor = MM_CALF;
    } else {
      g_manual_motor = (g_manual_motor == MM_CALF) ? MM_FOOT : MM_CALF;
    }
  }

  if (buttonsPoll(BTN_AUTO) == BTN_EV_SHORT) {
    buzzerSoundButton();
    if (g_mode == PM_MANUAL) {
      g_mode = PM_AUTO;
    } else {
      g_pattern = (PatternId)((g_pattern + 1) % PAT_COUNT);
    }
  }
}

static void handleRunning() {
  ButtonEvent ev = buttonsPoll(BTN_POWER);
  if (ev == BTN_EV_LONG) {
    enterParkingToStop();
    return;
  } else if (ev == BTN_EV_SHORT) {
    buzzerSoundPause();
    enterParkingToPause();
    return;
  }

  if (buttonsPoll(BTN_HEATING) == BTN_EV_SHORT) {
    buzzerSoundButton();
    heatToggle();
  }
}

static void handlePaused() {
  ButtonEvent ev = buttonsPoll(BTN_POWER);
  if (ev == BTN_EV_LONG) {
    enterStandbyFromPaused();
    return;
  } else if (ev == BTN_EV_SHORT) {
    buzzerSoundResume();
    heatOnResume();
    enterRunning();
    return;
  }
}

static void handleError() {
  if (buttonsPoll(BTN_POWER) == BTN_EV_LONG) {
    enterParkingToStop();
    return;
  }
}

// ---------- timer ----------
static void updateTimer() {
  uint32_t now = millis();
  uint32_t elapsed = now - g_last_sec_ms;
  if (elapsed < TIMER_MINUTE_MS) return;

  uint32_t mins = elapsed / TIMER_MINUTE_MS;
  g_last_sec_ms += mins * TIMER_MINUTE_MS;

  uint32_t dec = mins * 60;
  if (g_sec_left <= dec) {
    g_sec_left = 0;
    enterParkingToStop();
  } else {
    g_sec_left -= dec;
  }
}

// ---------- stall ----------
static void updateStall() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    if (!motorIsActive((MotorId)i)) { g_stall[i].positive = false; continue; }
    if (motorsGetDuty((MotorId)i) == 0) { g_stall[i].positive = false; continue; }

    if (!g_stall[i].positive) {
      g_stall[i].positive = true;
      g_stall[i].since_ms = now;
    }
    if (now - g_stall[i].since_ms >= STALL_TIMEOUT_MS) {
      SensorId sid = (i == MOTOR_FEET) ? SENS_FEET : SENS_CALVES;
      if (sensorsLastPulseAgeMs(sid) >= STALL_TIMEOUT_MS) {
        enterError();
        return;
      }
    }
  }
}

// ---------- parking state handlers ----------
static void drainButtons() {
  for (uint8_t i = 0; i < BTN_COUNT; i++) buttonsPoll((ButtonId)i);
}
static void handleParkingToPause() { drainButtons(); }
static void handleParkingToStop()  { drainButtons(); }

// ---------- public ----------
void fsmInit() {
  g_state = FSM_STANDBY;
  g_sec_left = PROGRAM_DURATION_MIN * 60UL;
  g_mode = PM_AUTO;
  g_manual_motor = MM_CALF;
  g_pattern = PAT_P1;
}

void fsmUpdate() {
  switch (g_state) {
    case FSM_STANDBY:            handleStandby(); break;
    case FSM_RUNNING:            handleRunning(); break;
    case FSM_PARKING_TO_PAUSE:   handleParkingToPause(); break;
    case FSM_PAUSED:             handlePaused();  break;
    case FSM_PARKING_TO_STOP:    handleParkingToStop();  break;
    case FSM_ERROR:              handleError();   break;
  }

  if (g_state == FSM_RUNNING) {
    updateStall();
    if (g_state == FSM_RUNNING) {
      applyPattern();
      updateTimer();
    }
  }

  displayUpdate();

  // --- Debug: печать переходов состояний ---
  static FsmState g_last_state = FSM_STANDBY;
  if (g_state != g_last_state) {
    static const char* NAMES[] = {
      "STANDBY", "RUNNING", "PARK->PAUSE", "PAUSED", "PARK->STOP", "ERROR"
    };
    Serial.print(F("[FSM] "));
    Serial.print(NAMES[g_last_state]);
    Serial.print(F(" -> "));
    Serial.print(NAMES[g_state]);
    Serial.print(F("  pat=P"));
    Serial.print(g_pattern + 1);
    Serial.print(F("  mode="));
    Serial.println(g_mode == PM_AUTO ? F("AUTO") : F("MANUAL"));
    g_last_state = g_state;
  }
}