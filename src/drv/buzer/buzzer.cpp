#include "buzzer.h"
#include "pins.h"

struct BuzzerNote {
  uint16_t n_div;
  uint16_t dur_ms;
};

static BuzzerNote g_queue[32];
static volatile uint8_t g_q_head = 0;
static volatile uint8_t g_q_tail = 0;

static volatile uint16_t g_remaining_ticks = 0;  // 0 = idle
static volatile uint16_t g_toggle_div = 0;
static volatile uint16_t g_toggle_cnt = 0;

// ---------- Очередь (push в критической секции) ----------
static void pushNote(uint16_t n_div, uint16_t dur_ms) {
  uint8_t sreg = SREG;
  cli();
  uint8_t next = (g_q_tail + 1) & 31;
  if (next != g_q_head) {
    g_queue[g_q_tail].n_div = n_div;
    g_queue[g_q_tail].dur_ms = dur_ms;
    g_q_tail = next;
  }
  SREG = sreg;
}

// ---------- ISR: 4 кГц, вызывается из Timer1 ----------
void buzzerISR() {
  if (g_remaining_ticks > 0) {
    if (g_toggle_div > 0) {
      if (++g_toggle_cnt >= g_toggle_div) {
        g_toggle_cnt = 0;
        PORTD ^= _BV(PD4);   // toggle D4
      }
    }
    g_remaining_ticks--;
  }

  if (g_remaining_ticks == 0) {
    // выключаем буззер
    PORTD &= ~_BV(PD4);

    // берём следующую ноту, если есть
    if (g_q_head != g_q_tail) {
      uint8_t idx = g_q_head;
      g_q_head = (idx + 1) & 31;
      uint16_t nd = g_queue[idx].n_div;
      uint16_t dm = g_queue[idx].dur_ms;
      g_toggle_div   = nd;
      g_toggle_cnt   = 0;
      uint32_t ticks = (uint32_t)dm * 4;   // 4 кГц = 250 мкс
      if (ticks > 65535) ticks = 65535;
      g_remaining_ticks = (uint16_t)ticks;
    }
  }
}

// ---------- Init ----------
void buzzerInit() {
  DDRD  |=  _BV(PD4);
  PORTD &= ~_BV(PD4);   // LOW по умолчанию
}

// ---------- API ----------
void buzzerPushNote(uint16_t n_div, uint16_t dur_ms) {
  pushNote(n_div, dur_ms);
}

void buzzerBeepSeq(uint16_t n_div, uint16_t on_ms, uint16_t off_ms, uint8_t count) {
  if (count == 0) return;
  for (uint8_t i = 0; i < count; i++) {
    pushNote(n_div, on_ms);
    if (i + 1 < count && off_ms > 0) pushNote(0, off_ms);
  }
}

void buzzerStop() {
  uint8_t sreg = SREG;
  cli();
  g_q_head = 0;
  g_q_tail = 0;
  g_remaining_ticks = 0;
  g_toggle_div = 0;
  g_toggle_cnt = 0;
  PORTD &= ~_BV(PD4);
  SREG = sreg;
}

// ---------- Стандартные звуки ----------
void buzzerSoundButton() { buzzerBeepSeq(BUZ_N_2K, 50, 0, 1); }
void buzzerSoundStart()  { buzzerBeepSeq(BUZ_N_2K, 100, 60, 2); }
void buzzerSoundStop()   { buzzerBeepSeq(BUZ_N_2K, 250, 100, 3); }
void buzzerSoundError()  { buzzerBeepSeq(BUZ_N_1K, 250, 100, 3); }
void buzzerSoundPause()  { buzzerBeepSeq(BUZ_N_2K, 100, 0, 1); }
void buzzerSoundResume() { buzzerBeepSeq(BUZ_N_2K, 100, 60, 2); }

// «Полёт валькирий» — октавой ниже (B3 -> D#4 -> F#4 -> ...), с артикуляцией 50 мс
static const uint16_t VK_N_DIV[] = {
  BUZ_N_250, 0, BUZ_N_333, 0, BUZ_N_400, 0,
  BUZ_N_250, 0, BUZ_N_333, 0, BUZ_N_400, 0,
  BUZ_N_500, 0, BUZ_N_400, 0, BUZ_N_333, 0,
  BUZ_N_250
};
static const uint16_t VK_DURS[] = {
  150, 50, 150, 50, 150, 50,
  150, 50, 150, 50, 150, 50,
  300, 50, 150, 50, 150, 50,
  300
};

void buzzerSoundPowerOn() {
  // Вариант B: B-F#-B-D | B-F#-B-D | F#-D-F#-A | A-D-A-D-F#-F#
  // Длительности подобраны для сохранения ритма "da-da-da-DUM"
  static const uint16_t N_DIV[] = {
    BUZ_N_B3, BUZ_N_Fs4, BUZ_N_B3, BUZ_N_D4,
    BUZ_N_B3, BUZ_N_Fs4, BUZ_N_B3, BUZ_N_D4,
    BUZ_N_Fs4, BUZ_N_D4, BUZ_N_Fs4, BUZ_N_A4,
    BUZ_N_A4, BUZ_N_D4, BUZ_N_A4, BUZ_N_D4,
    BUZ_N_Fs4, BUZ_N_Fs4
  };
  static const uint16_t DUR_MS[] = {
    200, 200, 200, 400,
    200, 200, 200, 400,
    200, 200, 200, 400,
    200, 200, 200, 200,
    200, 400  // последняя F# длиннее
  };
  const uint8_t n = sizeof(N_DIV) / sizeof(N_DIV[0]);
  for (uint8_t i = 0; i < n; i++) {
    pushNote(N_DIV[i], DUR_MS[i]);
  }
}