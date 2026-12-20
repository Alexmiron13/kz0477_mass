#include <Arduino.h>
#include "pins.h"
#include "seg_tables.h"
#include "display.h"
#include "buzzer.h"
#include "buttons.h"

static const char* BTN_NAMES[BTN_COUNT] = { "POWER", "HEATING", "MANUAL", "AUTO" };

void setup() {
  // 1) Безопасное состояние силовых выходов — САМОЕ ПЕРВОЕ
  pinMode(PIN_PWM_FEET,   OUTPUT); digitalWrite(PIN_PWM_FEET,   LOW);
  pinMode(PIN_PWM_CALVES, OUTPUT); digitalWrite(PIN_PWM_CALVES, LOW);
  pinMode(PIN_HEAT_CTRL,  OUTPUT); digitalWrite(PIN_HEAT_CTRL,  LOW);

  // 2) UART
  Serial.begin(115200);
  Serial.println(F("KZ0477 — Step 2: buttons + buzzer"));

  // 3) Буззер ДО displayInit (чтобы ISR Timer1 не сработал с неинициализированной очередью)
  buzzerInit();

  // 4) Кнопки
  buttonsInit();

  // 5) Дисплей (запускает Timer1 ISR — тот же, что и буззер)
  displayInit();

  // 6) Начальная индикация — STANDBY
  displaySetTimeNum(15);
  displaySetMode(MODE_IDX_P, 1);
  displaySetLeds(LED_BIT_AUTO);
  displaySetHeat(false);

  // 7) Мелодия при старте («Полёт валькирий», октавой ниже)
  buzzerSoundPowerOn();
}

void loop() {
  buttonsUpdate();

  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    ButtonEvent ev = buttonsPoll((ButtonId)i);
    if (ev == BTN_EV_NONE) continue;

    Serial.print(F("[BTN] "));
    Serial.print(BTN_NAMES[i]);
    Serial.println(ev == BTN_EV_SHORT ? F(" SHORT") : F(" LONG"));

    // Звук нажатия (для теста все кнопки — одинаковый «клик»)
    buzzerSoundButton();
  }
}