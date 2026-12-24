#pragma once
#include <stdint.h>

enum PatternId : uint8_t { PAT_P1 = 0, PAT_P2 = 1, PAT_P3 = 2, PAT_COUNT = 3 };

struct PatternStep {
  uint8_t  duty_pct;   // 0..100
  uint16_t dur_ms;
};

const PatternStep* programsGetSteps(PatternId id, uint8_t* count_out);