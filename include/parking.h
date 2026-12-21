#pragma once
#include <stdint.h>

typedef void (*ParkingDoneFn)(bool success);

void parkingInit();
bool parkingStart(uint8_t motor_mask, uint32_t timeout_ms, ParkingDoneFn cb = nullptr);
void parkingUpdate();                       // в loop()
bool parkingIsActive();
void parkingAbort();