#pragma once
#include <Arduino.h>

// N-делитель для 4 кГц ISR:
//   N=1 -> 2 кГц, N=2 -> 1 кГц, N=4 -> 500 Гц,
//   N=5 -> 400 Гц, N=6 -> 333 Гц, N=8 -> 250 Гц
//   N=0 -> пауза (D4=LOW)
#define BUZ_N_2K   1
#define BUZ_N_1K   2
#define BUZ_N_500  4
#define BUZ_N_400  5
#define BUZ_N_333  6
#define BUZ_N_250  8

void buzzerInit();
void buzzerISR();               // вызывается из Timer1 ISR

// Примитивы (добавляют ноты в очередь, не блокируют)
void buzzerPushNote(uint16_t n_div, uint16_t dur_ms);
void buzzerBeepSeq(uint16_t n_div, uint16_t on_ms, uint16_t off_ms, uint8_t count);
void buzzerStop();              // очистить очередь + D4=LOW

// Стандартные звуки (по ТЗ)
void buzzerSoundButton();       // 50 мс, 2 кГц
void buzzerSoundStart();        // 2 x 100 мс, 2 кГц, пауза 60 мс
void buzzerSoundStop();         // 3 x 250 мс, 2 кГц, пауза 100 мс
void buzzerSoundError();        // 3 x 250 мс, 1 кГц, пауза 100 мс
void buzzerSoundPause();        // 100 мс, 2 кГц
void buzzerSoundResume();       // 2 x 100 мс, 2 кГц, пауза 60 мс
void buzzerSoundPowerOn();      // «Полёт валькирий» октавой ниже, ~2 с