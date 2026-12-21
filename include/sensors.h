#pragma once
#include <stdint.h>

enum SensorId : uint8_t { SENS_FEET = 0, SENS_CALVES = 1, SENS_COUNT = 2 };

void     sensorsInit();
uint16_t sensorsReadRaw(SensorId id);         // 0..1023
void     sensorsUpdate();                      // в loop(): с гистерезисом, обновляет last_pulse
bool     sensorsIsBlocked(SensorId id);       // true = луч перекрыт (~1023)
bool     sensorsIsOpen(SensorId id);          // true = луч открыт (~92) = ПАРКОВКА
uint32_t sensorsLastPulseAgeMs(SensorId id);  // мс с последнего перехода
void     sensorsResetStall(SensorId id);      // сбросить таймер stall (при старте мотора)