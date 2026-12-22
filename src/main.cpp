#include <Arduino.h>
#include "pins.h"
#include "seg_tables.h"
#include "display.h"
#include "buzzer.h"
#include "buttons.h"
#include "motors.h"
#include "sensors.h"
#include "parking.h"

// ---------- мини-FSM теста ----------
enum TestState : uint8_t { TS_IDLE, TS_RUNNING, TS_PARKING };
static TestState g_ts        = TS_IDLE;
static uint32_t  g_ts_start  = 0;
static uint32_t  g_ts_dur    = 0;

static void testParkingDone(bool ok) {
  Serial.print(F("[TEST] parking "));
  Serial.println(ok ? F("OK") : F("TIMEOUT"));
  g_ts = TS_IDLE;
}

static void testStart(uint8_t duty_pct, uint32_t dur_ms) {
  if (g_ts != TS_IDLE) { Serial.println(F("[TEST] busy")); return; }
  uint8_t d = (uint16_t)duty_pct * 255 / 100;
  motorsSetDuty(MOTOR_FEET,   d);
  motorsSetDuty(MOTOR_CALVES, d);
  sensorsResetStall(SENS_FEET);
  sensorsResetStall(SENS_CALVES);
  g_ts       = TS_RUNNING;
  g_ts_start = millis();
  g_ts_dur   = dur_ms;
  Serial.print(F("[TEST] run duty=")); Serial.print(duty_pct); Serial.print(F("% dur=")); Serial.println(dur_ms);
}

static void testUpdate() {
  if (g_ts == TS_RUNNING) {
    if (millis() - g_ts_start >= g_ts_dur) {
      motorsStopAll();
      Serial.println(F("[TEST] run done -> parking"));
      parkingStart(MOTOR_MASK_BOTH, 5000, testParkingDone);
      g_ts = TS_PARKING;
    }
  } else if (g_ts == TS_PARKING) {
    if (!parkingIsActive()) g_ts = TS_IDLE;
  }
}

void testAbort() {
  motorsStopAll();
  g_ts = TS_IDLE;
}

void setup() {
  // 1) Безопасность: силовые — LOW, Timer2 — 0
  motorsInit();
  pinMode(PIN_HEAT_CTRL, OUTPUT); digitalWrite(PIN_HEAT_CTRL, LOW);

  Serial.begin(115200);
  Serial.println(F("KZ0477 — Step 3: motors + sensors"));

  buzzerInit();
  buttonsInit();
  displayInit();
  sensorsInit();
  parkingInit();

  // Дисплей — STANDBY
  displaySetTimeNum(15);
  displaySetMode(MODE_IDX_P, 1);
  displaySetLeds(LED_BIT_AUTO);
  displaySetHeat(false);

  // Мелодия
  buzzerSoundPowerOn();

  // Стартовая парковка (тихо, до 8 с)
  Serial.println(F("[INIT] parking on boot..."));
  parkingStart(MOTOR_MASK_BOTH, 8000, [](bool ok) {   // было 5000
    Serial.print(F("[INIT] parking ")); Serial.println(ok ? F("OK") : F("TIMEOUT"));
  });
}

void loop() {
  buttonsUpdate();
  sensorsUpdate();
  parkingUpdate();
  testUpdate();

  // Управление тестом кнопками (в боевой прошивке это делает FSM)
  if (buttonsPoll(BTN_POWER)   == BTN_EV_SHORT) { buzzerSoundButton(); testStart(77,  2000); }
  if (buttonsPoll(BTN_HEATING) == BTN_EV_SHORT) { buzzerSoundButton(); testStart(85,  2000); }
  if (buttonsPoll(BTN_MANUAL)  == BTN_EV_SHORT) { buzzerSoundButton(); testStart(100, 2000); }
  if (buttonsPoll(BTN_AUTO)    == BTN_EV_SHORT) { buzzerSoundButton(); Serial.println(F("[TEST] abort")); testAbort(); }

  // Serial-лог каждые 200 мс
  static uint32_t last_log = 0;
  if (millis() - last_log >= 200) {
    last_log = millis();
    Serial.print(F("[SENS] F=")); Serial.print(sensorsReadRaw(SENS_FEET));
    Serial.print(sensorsIsBlocked(SENS_FEET) ? F("B") : F("O"));
    Serial.print(F(" C=")); Serial.print(sensorsReadRaw(SENS_CALVES));
    Serial.print(sensorsIsBlocked(SENS_CALVES) ? F("B") : F("O"));
    Serial.print(F(" duty F=")); Serial.print(OCR2B);
    Serial.print(F(" C=")); Serial.print(OCR2A);
    Serial.println();
  }
}