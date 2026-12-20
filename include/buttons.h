#pragma once
#include <Arduino.h>


enum ButtonId : uint8_t {
  BTN_POWER = 0,
  BTN_HEATING,
  BTN_MANUAL,
  BTN_AUTO,
  BTN_COUNT
};

enum ButtonEvent : uint8_t {
  BTN_EV_NONE = 0,
  BTN_EV_SHORT,
  BTN_EV_LONG,
};

void buttonsInit();
void buttonsUpdate();                              // вызывать в loop()

ButtonEvent buttonsPoll(ButtonId id);              // взять и сбросить событие