#include <Arduino.h>
#include "pins.h"
#include "display.h"
#include "buzzer.h"
#include "buttons.h"
#include "motors.h"
#include "sensors.h"
#include "parking.h"
#include "heat.h"
#include "programs.h"
#include "fsm.h"

void setup() {
  // 1) Силовые — безопасное состояние
  motorsInit();
  heatInit();
  pinMode(PIN_HEAT_CTRL, OUTPUT);

  // 2) UART
  Serial.begin(115200);
  Serial.println(F("KZ0477 — Step 5: full FSM"));

  // 3) Периферия
  buzzerInit();
  buttonsInit();
  displayInit();
  sensorsInit();
  parkingInit();

  // 4) FSM + мелодия
  fsmInit();
  buzzerSoundPowerOn();

  // 5) Парковка при старте (в фоне)
  Serial.println(F("[INIT] parking on boot..."));
  parkingStart(MOTOR_MASK_BOTH, 8000, [](bool ok) {
    Serial.print(F("[INIT] parking "));
    Serial.println(ok ? F("OK") : F("TIMEOUT"));
  });
}

void loop() {
  buttonsUpdate();
  sensorsUpdate();
  parkingUpdate();
  heatUpdate();
  fsmUpdate();
}