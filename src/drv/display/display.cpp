#include <Arduino.h>
#include "display.h"
#include "pins.h"
#include "seg_tables.h"
#include "buzzer.h"
// ---------- Буферы (пишутся в loop, читаются в ISR) ----------
static volatile uint8_t g_time[2] = { SEG_TIME_BLANK, SEG_TIME_BLANK };
static volatile uint8_t g_mode[2] = { 0x00, 0x00 };
static volatile uint8_t g_ledMask = 0;
static volatile bool    g_heat    = false;

// ---------- Быстрые PORT-макросы ----------
#define SR_DATA_HIGH()  (PORTD |=  _BV(PD5))
#define SR_DATA_LOW()   (PORTD &= ~_BV(PD5))
#define SR_CLK_HIGH()   (PORTD |=  _BV(PD6))
#define SR_CLK_LOW()    (PORTD &= ~_BV(PD6))

#define CAT_TIME_10_OFF()  (PORTD |=  _BV(PD7))
#define CAT_TIME_10_ON()   (PORTD &= ~_BV(PD7))
#define CAT_TIME_1_OFF()   (PORTB |=  _BV(PB0))
#define CAT_TIME_1_ON()    (PORTB &= ~_BV(PB0))
#define CAT_MODE_10_OFF()  (PORTB |=  _BV(PB1))
#define CAT_MODE_10_ON()   (PORTB &= ~_BV(PB1))
#define CAT_MODE_1_OFF()   (PORTB |=  _BV(PB2))
#define CAT_MODE_1_ON()    (PORTB &= ~_BV(PB2))
#define CAT_LEDS_OFF()     (PORTD |=  _BV(PD2))   // D2 (переразводка!)
#define CAT_LEDS_ON()      (PORTD &= ~_BV(PD2))

#define LED_HEAT_OFF()     (PORTB |=  _BV(PB4))   // D12=HIGH -> L4 off
#define LED_HEAT_ON()      (PORTB &= ~_BV(PB4))   // D12=LOW  -> L4 может гореть

// ============================================================
// ВАЖНО: названия DIG_*_1 / DIG_*_10 в схеме обманчивы.
// По факту (проверено на железе):
//   DIG_*_1  -> CC_DIG1 -> LEFT  = TENS
//   DIG_*_10 -> CC_DIG2 -> RIGHT = ONES
// ============================================================
#define CAT_TIME_TENS_OFF()  CAT_TIME_1_OFF()
#define CAT_TIME_TENS_ON()   CAT_TIME_1_ON()
#define CAT_TIME_ONES_OFF()  CAT_TIME_10_OFF()
#define CAT_TIME_ONES_ON()   CAT_TIME_10_ON()
#define CAT_MODE_TENS_OFF()  CAT_MODE_1_OFF()
#define CAT_MODE_TENS_ON()   CAT_MODE_1_ON()
#define CAT_MODE_ONES_OFF()  CAT_MODE_10_OFF()
#define CAT_MODE_ONES_ON()   CAT_MODE_10_ON()

static inline void blankAll() {
  CAT_TIME_10_OFF();
  CAT_TIME_1_OFF();
  CAT_MODE_10_OFF();
  CAT_MODE_1_OFF();
  CAT_LEDS_OFF();
  LED_HEAT_OFF();
}

void displaySetTimeBytes(uint8_t tens_byte, uint8_t ones_byte) {
  g_time[0] = tens_byte;
  g_time[1] = ones_byte;
}

// Сдвиг 8 бит MSB-first: Q7 вдвигается первым, Q0 — последним.
static inline void shiftOut164(uint8_t val) {
  for (int8_t i = 7; i >= 0; i--) {
    if (val & (1 << i)) SR_DATA_HIGH(); else SR_DATA_LOW();
    SR_CLK_HIGH();
    SR_CLK_LOW();
  }
}

// ---------- ISR Timer1: 4 кГц, 5 фаз ----------
static volatile uint8_t g_phase = 0;

ISR(TIMER1_COMPA_vect) {
  blankAll();                       // 1) анти-ghosting

  uint8_t phase = g_phase;
  g_phase = (phase + 1 == 5) ? 0 : (phase + 1);

  switch (phase) {
    case 0: // TIME tens -> LEFT
      shiftOut164(g_time[0]);
      CAT_TIME_TENS_ON();           // D8 = CC_DIG1 = LEFT
      break;
    case 1: // TIME ones -> RIGHT
      shiftOut164(g_time[1]);
      CAT_TIME_ONES_ON();           // D7 = CC_DIG2 = RIGHT
      break;
    case 2: // MODE tens -> LEFT
      shiftOut164(g_mode[0]);
      CAT_MODE_TENS_ON();           // D10 = CC_DIG1 = LEFT
      break;
    case 3: // MODE ones -> RIGHT
      shiftOut164(g_mode[1]);
      CAT_MODE_ONES_ON();           // D9 = CC_DIG2 = RIGHT
      break;
    case 4: { // LEDs + HEAT
      uint8_t mask = g_ledMask;
      bool heat = g_heat;
      if (heat) mask |= LED_BIT_HEAT; else mask &= ~LED_BIT_HEAT;
      shiftOut164(mask);
      CAT_LEDS_ON();                // D2=LOW
      if (heat) LED_HEAT_ON();      // D12=LOW
      break;
    }
  }
  buzzerISR(); 
}

// ---------- Init ----------
void displayInit() {
  // Сначала DDR+PORT одной операцией, чтобы катоды с первой секунды были HIGH
  // (никакой кратковременной вспышки при старте)
  DDRD  |= _BV(PD2) | _BV(PD5) | _BV(PD6) | _BV(PD7);
  PORTD |= _BV(PD2) | _BV(PD7);                   // D2, D7 -> HIGH; D5, D6 -> LOW

  DDRB  |= _BV(PB0) | _BV(PB1) | _BV(PB2) | _BV(PB4);
  PORTB |= _BV(PB0) | _BV(PB1) | _BV(PB2) | _BV(PB4);

  // Timer1 CTC 4 кГц
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = _BV(WGM12) | _BV(CS10);   // CTC, prescaler 1
  OCR1A  = 3999;                      // 16 MHz / 4000 = 4 кГц
  TIMSK1 = _BV(OCIE1A);
  interrupts();
}

void displaySetTime(uint8_t tens, uint8_t ones) {
  g_time[0] = SEG_TIME_DIGIT[tens % 10];
  g_time[1] = SEG_TIME_DIGIT[ones % 10];
}

void displaySetMode(uint8_t idx_tens, uint8_t idx_ones) {
  const uint8_t N = sizeof(SEG_MODE_CHAR);
  g_mode[0] = SEG_MODE_CHAR[idx_tens < N ? idx_tens : MODE_IDX_BLANK];
  g_mode[1] = SEG_MODE_CHAR[idx_ones < N ? idx_ones : MODE_IDX_BLANK];
}

void displayBlankTime() {
  g_time[0] = SEG_TIME_BLANK;
  g_time[1] = SEG_TIME_BLANK;
}

void displayBlankMode() {
  g_mode[0] = SEG_MODE_CHAR[MODE_IDX_BLANK];
  g_mode[1] = SEG_MODE_CHAR[MODE_IDX_BLANK];
}

void displaySetLeds(uint8_t mask) { g_ledMask = mask; }
void displaySetHeat(bool on)      { g_heat    = on; }