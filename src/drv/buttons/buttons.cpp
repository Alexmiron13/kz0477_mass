#include "buttons.h"
#include "pins.h"

static const uint8_t PIN_BTN[BTN_COUNT] = {
  PIN_BTN_POWER, PIN_BTN_HEATING, PIN_BTN_MANUAL, PIN_BTN_AUTO
};

struct BtnState {
  uint8_t  stable_level;     // 0 = LOW (нажата), 1 = HIGH (отпущена)
  uint8_t  last_raw;
  uint32_t last_change_ms;
  uint32_t press_start_ms;
  bool     long_fired;
  uint8_t  pending_event;    // ButtonEvent
};

static BtnState g_btn[BTN_COUNT];

static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_MS     = 3000;

void buttonsInit() {
  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    pinMode(PIN_BTN[i], INPUT);   // внешний pull-up 6.82 кОм к +5В
    uint8_t lvl = digitalRead(PIN_BTN[i]) ? 1 : 0;
    g_btn[i].stable_level    = lvl;
    g_btn[i].last_raw        = lvl;
    g_btn[i].last_change_ms  = millis();
    g_btn[i].press_start_ms  = 0;
    g_btn[i].long_fired      = false;
    g_btn[i].pending_event   = BTN_EV_NONE;
  }
}

void buttonsUpdate() {
  uint32_t now = millis();

  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    BtnState& b = g_btn[i];
    uint8_t raw = digitalRead(PIN_BTN[i]) ? 1 : 0;

    if (raw != b.last_raw) {
      b.last_raw       = raw;
      b.last_change_ms = now;
    } else if (raw != b.stable_level && (now - b.last_change_ms) >= DEBOUNCE_MS) {
      uint8_t prev = b.stable_level;
      b.stable_level = raw;

      if (prev == 1 && raw == 0) {
        // нажатие
        b.press_start_ms = now;
        b.long_fired     = false;
      } else {
        // отпускание
        if (!b.long_fired) {
          b.pending_event = BTN_EV_SHORT;
        }
        b.long_fired = false;
      }
    }

    // LONG: пока кнопка удерживается и ещё не сработало
    if (b.stable_level == 0 && !b.long_fired) {
      if ((now - b.press_start_ms) >= LONG_MS) {
        b.long_fired    = true;
        b.pending_event = BTN_EV_LONG;
      }
    }
  }
}

ButtonEvent buttonsPoll(ButtonId id) {
  if (id >= BTN_COUNT) return BTN_EV_NONE;
  ButtonEvent ev = (ButtonEvent)g_btn[id].pending_event;
  g_btn[id].pending_event = BTN_EV_NONE;
  return ev;
}