#pragma once
#include <Arduino.h>

void buzzerInit();
void buzzerISR();               // вызывается из Timer1 ISR (4 кГц)

// Низкоуровневый: thresh = 512000/freq (0 = пауза)
void buzzerPushNoteThresh(uint16_t thresh, uint16_t dur_ms);

// Основной API: частота в Гц + длительность в мс
void buzzerPushNoteHz(uint16_t freq_hz, uint16_t dur_ms);

// Последовательность (freq, on_ms, off_ms, count)
void buzzerBeepSeqHz(uint16_t freq_hz, uint16_t on_ms, uint16_t off_ms, uint8_t count);

void buzzerStop();

// Стандартные звуки
void buzzerSoundButton();       // 50 мс, 2 кГц
void buzzerSoundStart();        // 2 x 100 мс, 2 кГц, пауза 60 мс
void buzzerSoundStop();         // 3 x 250 мс, 2 кГц, пауза 100 мс
void buzzerSoundError();        // 3 x 250 мс, 1 кГц, пауза 100 мс
void buzzerSoundPause();        // 100 мс, 2 кГц
void buzzerSoundResume();       // 2 x 100 мс, 2 кГц, пауза 60 мс
void buzzerSoundPowerOn();      // «Полёт валькирий», ~15 с
bool buzzerIsPlaying();