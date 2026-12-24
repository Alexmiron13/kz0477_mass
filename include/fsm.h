#pragma once
#include <stdint.h>

enum FsmState : uint8_t {
  FSM_STANDBY,
  FSM_RUNNING,
  FSM_PARKING_TO_PAUSE,
  FSM_PAUSED,
  FSM_PARKING_TO_STOP,
  FSM_ERROR,
};

enum PatternMode : uint8_t { PM_AUTO, PM_MANUAL };
enum ManualMotor : uint8_t { MM_CALF, MM_FOOT };

void fsmInit();
void fsmUpdate();