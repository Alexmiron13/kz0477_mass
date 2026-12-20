#include <Arduino.h>
#include "pins.h"
#include "seg_tables.h"
#include "display.h"

void setup() {
  // 1) Безопасное состояние силовых выходов — САМОЕ ПЕРВОЕ
  pinMode(PIN_PWM_FEET,   OUTPUT); digitalWrite(PIN_PWM_FEET,   LOW);
  pinMode(PIN_PWM_CALVES, OUTPUT); digitalWrite(PIN_PWM_CALVES, LOW);
  pinMode(PIN_HEAT_CTRL,  OUTPUT); digitalWrite(PIN_HEAT_CTRL,  LOW);
  pinMode(PIN_BUZZER,     OUTPUT); digitalWrite(PIN_BUZZER,     LOW);

  // 2) UART для отладки
  Serial.begin(115200);
  Serial.println(F("KZ0477 display test — Step 1"));

  // 3) Дисплей
  displayInit();

  // Стартовое состояние как в STANDBY
  displaySetTimeNum(15);
  displaySetMode(MODE_IDX_P, 1);
  displaySetLeds(LED_BIT_AUTO);
  displaySetHeat(false);
}

void loop() {
  static uint32_t t = 0;
  static uint8_t step = 0;

  if (millis() - t >= 2000) {
    t = millis();
    switch (step++ % 6) {
      case 0: // "15" "P1" AUTO — как STANDBY
        displaySetTimeNum(15);
        displaySetMode(MODE_IDX_P, 1);
        displaySetLeds(LED_BIT_AUTO);
        displaySetHeat(false);
        Serial.println(F("test: 15/P1/AUTO"));
        break;
      case 1: // "14" "P2" — FOOT&CALF + CALF + FOOT + HEAT
        displaySetTimeNum(14);
        displaySetMode(MODE_IDX_P, 2);
        displaySetLeds(LED_BIT_FOOT_CALF | LED_BIT_CALF | LED_BIT_FOOT);
        displaySetHeat(true);
        Serial.println(F("test: 14/P2/F+C+F + HEAT"));
        break;
      case 2: // "13" "P3" — только FOOT
        displaySetTimeNum(13);
        displaySetMode(MODE_IDX_P, 3);
        displaySetLeds(LED_BIT_FOOT);
        displaySetHeat(false);
        Serial.println(F("test: 13/P3/FOOT"));
        break;
      case 3: // "00" "Er" — ошибка
        displaySetTimeNum(0);
        displaySetMode(MODE_IDX_E, MODE_IDX_r);   // было MODE_IDX_E, MODE_IDX_R
        displaySetLeds(0);
        displaySetHeat(false);
        Serial.println(F("test: 00/Er"));
        break;
      case 4: // "88" "88" + все LEDs + HEAT
        displaySetTimeNum(88);
        displaySetMode(8, 8);
        displaySetLeds(LED_BIT_FOOT_CALF | LED_BIT_CALF | LED_BIT_FOOT | LED_BIT_AUTO);
        displaySetHeat(true);
        Serial.println(F("test: 88/88/ALL"));
        break;
      case 5: // blank
        displayBlankTime();
        displayBlankMode();
        displaySetLeds(0);
        displaySetHeat(false);
        Serial.println(F("test: blank"));
        break;
    }
  }
}