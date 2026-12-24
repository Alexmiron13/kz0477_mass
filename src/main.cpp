#include <Arduino.h>
#include "pins.h"
#include "seg_tables.h"
#include "display.h"
#include "buzzer.h"
#include "buttons.h"
#include "motors.h"
#include "sensors.h"
#include "parking.h"
#include "heat.h"

static void parkDone(bool ok) {
  Serial.print(F("[INIT] parking "));
  Serial.println(ok ? F("OK") : F("TIMEOUT"));
}

void setup() {
  // 1) Силовые — безопасное состояние
  motorsInit();
  heatInit();                         // A0 = LOW, L4 = off
  pinMode(PIN_HEAT_CTRL, OUTPUT);     // дублируется в heatInit

  // 2) UART
  Serial.begin(115200);
  Serial.println(F("KZ0477 — Step 4: heat test"));

  // 3) Периферия
  buzzerInit();
  buttonsInit();
  displayInit();
  sensorsInit();
  parkingInit();

  // 4) Начальный дисплей — STANDBY
  displaySetTimeNum(15);
  displaySetMode(MODE_IDX_P, 1);
  displaySetLeds(LED_BIT_AUTO);
  // displaySetHeat(false) уже вызван в heatInit

  // 5) Мелодия
  buzzerSoundPowerOn();

  // 6) Парковка при старте (как в Шаге 3)
  Serial.println(F("[INIT] parking on boot..."));
  parkingStart(MOTOR_MASK_BOTH, 8000, parkDone);
}

void loop() {
  buttonsUpdate();
  sensorsUpdate();
  parkingUpdate();
  heatUpdate();

  // --- HEATING: toggle ---
  if (buttonsPoll(BTN_HEATING) == BTN_EV_SHORT) {
    buzzerSoundButton();
    heatToggle();
    Serial.print(F("[HEAT] "));
    Serial.print(heatIsOn() ? F("ON ") : F("OFF "));
    uint32_t rem = heatRemainingMs();
    if (rem > 0) {
      Serial.print(F("rem="));
      Serial.print(rem / 1000);
      Serial.print(F("s"));
    }
    Serial.println();
  }

  // --- Остальные кнопки: только писк и лог ---
  if (buttonsPoll(BTN_POWER)  == BTN_EV_SHORT) { buzzerSoundButton(); Serial.println(F("[BTN] POWER"));  }
  if (buttonsPoll(BTN_MANUAL) == BTN_EV_SHORT) { buzzerSoundButton(); Serial.println(F("[BTN] MANUAL")); }
  if (buttonsPoll(BTN_AUTO)   == BTN_EV_SHORT) { buzzerSoundButton(); Serial.println(F("[BTN] AUTO"));   }

  // --- Периодический лог ---
  static uint32_t last_log = 0;
  if (millis() - last_log >= 500) {
    last_log = millis();
    Serial.print(F("[STAT] heat=")); Serial.print(heatIsOn() ? F("ON") : F("OFF"));
    uint32_t rem = heatRemainingMs();
    if (rem > 0) {
      Serial.print(F(" rem=")); Serial.print(rem / 1000); Serial.print(F("s"));
    }
    Serial.println();
  }
}