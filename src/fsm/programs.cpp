#include "programs.h"

// P1 — лёгкий: 6 с цикл, ramp 77→85→77%
static const PatternStep P1[] = {
  {77, 1000}, {80, 1000}, {83, 1000}, {85, 1000}, {83, 1000}, {80, 1000}
};

// P2 — средний: 5 с цикл, 3 с ON(85%) / 2 с OFF
static const PatternStep P2[] = {
  {85, 3000}, {0, 2000}
};

// P3 — интенсив: 5 с цикл, 4 с ON(100%) / 1 с OFF
static const PatternStep P3[] = {
  {100, 4000}, {0, 1000}
};

const PatternStep* programsGetSteps(PatternId id, uint8_t* count_out) {
  switch (id) {
    case PAT_P1: *count_out = sizeof(P1) / sizeof(P1[0]); return P1;
    case PAT_P2: *count_out = sizeof(P2) / sizeof(P2[0]); return P2;
    case PAT_P3: *count_out = sizeof(P3) / sizeof(P3[0]); return P3;
    default:     *count_out = 0; return nullptr;
  }
}