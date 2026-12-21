#pragma once
#include <stdint.h>

enum MotorId : uint8_t { MOTOR_FEET = 0, MOTOR_CALVES = 1, MOTOR_COUNT = 2 };

// Маска моторов (для parking, FSM)
#define MOTOR_MASK_FEET    0x01
#define MOTOR_MASK_CALVES  0x02
#define MOTOR_MASK_BOTH    (MOTOR_MASK_FEET | MOTOR_MASK_CALVES)

void motorsInit();
void motorsSetDuty(MotorId m, uint8_t duty);   // 0..255
uint8_t motorsGetDuty(MotorId m);
void motorsStopAll();