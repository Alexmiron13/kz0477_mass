#pragma once
#include <stdint.h>

void heatInit();
void heatSet(bool on);
void heatToggle();
bool heatIsOn();
void heatUpdate();              // вызывать в loop() — обрабатывает 5-мин таймер
uint32_t heatRemainingMs();     // 0 = таймер не активен

// --- Для Шага 5 (FSM). Пока не вызываются ---
void heatOnProgramStart();      // отменить 5-мин таймер (heat до конца программы)
void heatForceOff();            // стоп программы / ERROR
void heatOnPause();             // запомнить + выключить
void heatOnResume();            // восстановить

void heatSetProgramActive(bool active);

// Сбросить флаг паузы БЕЗ восстановления состояния heat
// (используется при выходе из PAUSED в STANDBY — heat должен быть off)
void heatClearPause();