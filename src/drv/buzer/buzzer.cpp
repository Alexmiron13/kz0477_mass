#include "buzzer.h"
#include "pins.h"


// ============================================================
// Imperial March (Star Wars) — 9 нот, ~4.5 с
// Ноты (G minor): G G G Eb Bb G Eb Bb G
// Базовые частоты: G4=392, Eb4=311, Bb4=466
// Ритм: q q q e q. e q. e h  (9.5 долей)
//
// IM_TRANSPOSE: 1 = как написано (392..466 Гц),
//               2 = +1 октава (784..932 Гц) — рекомендуется для пьезо,
//               3 = +1.5 октавы (1176..1398 Гц) — «звонко»
// IM_GAP: пауза между нотами, мс (для чёткого ритма)
// ============================================================
#define IM_TRANSPOSE   2
#define IM_GAP         20
struct BuzzerNote {
  uint16_t thresh;   // 512000 / freq_hz (0 = пауза)
  uint16_t dur_ms;
};

static BuzzerNote g_queue[64];
static volatile uint8_t g_q_head = 0;
static volatile uint8_t g_q_tail = 0;

static volatile uint16_t g_remaining_ticks = 0;  // 0 = idle
static volatile uint16_t g_phase_thresh   = 0;   // 0 = silence
static volatile uint16_t g_phase_acc      = 0;

// ---------- Внутренний push (критическая секция) ----------
static void pushThresh(uint16_t thresh, uint16_t dur_ms) {
  uint8_t sreg = SREG;
  cli();
  uint8_t next = (g_q_tail + 1) & 63;
  if (next != g_q_head) {
    g_queue[g_q_tail].thresh = thresh;
    g_queue[g_q_tail].dur_ms = dur_ms;
    g_q_tail = next;
  }
  SREG = sreg;
}

static inline uint16_t freqToThresh(uint16_t hz) {
  if (hz == 0) return 0;
  return (uint16_t)(512000UL / hz);
}

// ---------- ISR: 4 кГц, вызывается из Timer1 ----------
void buzzerISR() {
  if (g_remaining_ticks > 0) {
    if (g_phase_thresh > 0) {
      g_phase_acc += 256;
      if (g_phase_acc >= g_phase_thresh) {
        g_phase_acc -= g_phase_thresh;
        PORTD ^= _BV(PD4);
      }
    }
    g_remaining_ticks--;
  }

  if (g_remaining_ticks == 0) {
    PORTD &= ~_BV(PD4);   // note ended -> silence

    if (g_q_head != g_q_tail) {
      uint8_t idx = g_q_head;
      g_q_head = (idx + 1) & 63;
      g_phase_thresh = g_queue[idx].thresh;
      g_phase_acc    = 0;
      uint32_t ticks = (uint32_t)g_queue[idx].dur_ms * 4;
      if (ticks > 65535) ticks = 65535;
      g_remaining_ticks = (uint16_t)ticks;
    }
  }
}

// ---------- Init ----------
void buzzerInit() {
  DDRD  |=  _BV(PD4);
  PORTD &= ~_BV(PD4);
}

// ---------- API ----------
void buzzerPushNoteThresh(uint16_t thresh, uint16_t dur_ms) {
  pushThresh(thresh, dur_ms);
}

void buzzerPushNoteHz(uint16_t freq_hz, uint16_t dur_ms) {
  pushThresh(freqToThresh(freq_hz), dur_ms);
}

void buzzerBeepSeqHz(uint16_t freq_hz, uint16_t on_ms, uint16_t off_ms, uint8_t count) {
  if (count == 0) return;
  for (uint8_t i = 0; i < count; i++) {
    pushThresh(freqToThresh(freq_hz), on_ms);
    if (i + 1 < count && off_ms > 0) {
      pushThresh(0, off_ms);   // silence
    }
  }
}

void buzzerStop() {
  uint8_t sreg = SREG;
  cli();
  g_q_head = 0;
  g_q_tail = 0;
  g_remaining_ticks = 0;
  g_phase_thresh = 0;
  g_phase_acc = 0;
  PORTD &= ~_BV(PD4);
  SREG = sreg;
}

bool buzzerIsPlaying() {
  return (g_remaining_ticks > 0) || (g_q_head != g_q_tail);
}

// ---------- Стандартные звуки ----------
void buzzerSoundButton() { buzzerBeepSeqHz(2000, 50,  0,   1); }
void buzzerSoundStart()  { buzzerBeepSeqHz(2000, 100, 60,  2); }
void buzzerSoundStop()   { buzzerBeepSeqHz(2000, 250, 100, 3); }
void buzzerSoundError()  { buzzerBeepSeqHz(1000, 250, 100, 3); }
void buzzerSoundPause()  { buzzerBeepSeqHz(2000, 100, 0,   1); }
void buzzerSoundResume() { buzzerBeepSeqHz(2000, 100, 60,  2); }

// ============================================================
// Imperial March (Star Wars) — 9 нот, ~4.5 с
// Ноты (G minor): G G G Eb Bb G Eb Bb G
// Базовые частоты: G4=392, Eb4=311, Bb4=466
// Ритм: q q q e q. e q. e h  (9.5 долей)
//
// IM_TRANSPOSE: 1 = как написано (392..466 Гц),
//               2 = +1 октава (784..932 Гц) — рекомендуется для пьезо,
//               3 = +1.5 октавы (1176..1398 Гц) — «звонко»
// IM_GAP: пауза между нотами, мс (для чёткого ритма)
// ============================================================
#define IM_TRANSPOSE   2
#define IM_GAP         20

void buzzerSoundPowerOn() {
  static const uint16_t F[] = {
    392, 392, 392,           // G G G        (q q q)
    311, 466,                // Eb Bb        (e q.)
    392, 311,                // G Eb         (e q.)
    466, 392                 // Bb G         (e h)
  };
  static const uint16_t D[] = {
    474, 474, 474,
    237, 711,
    237, 711,
    237, 948                 // total = 4503 ms ≈ 4.5 s
  };

  for (uint8_t i = 0; i < 9; i++) {
    uint16_t freq = (uint16_t)F[i] * IM_TRANSPOSE;
    if (freq > 4000) freq = 4000;
    uint16_t d = D[i];
    if (i < 8) d -= IM_GAP;              // короче на длительность паузы
    buzzerPushNoteHz(freq, d);
    if (i < 8) buzzerPushNoteHz(0, IM_GAP);  // пауза после ноты
  }
}