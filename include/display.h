#pragma once
#include <stdint.h>
#include <stdbool.h>

// #ifdef __cplusplus
// extern "C" {
// #endif

void displayInit(void);

void displaySetTime(uint8_t tens, uint8_t ones);
void displaySetMode(uint8_t idx_tens, uint8_t idx_ones);
void displaySetLeds(uint8_t mask);
void displaySetHeat(bool on);
void displayBlankTime();
void displayBlankMode();

static inline void displaySetTimeNum(uint8_t n) {
  displaySetTime(n / 10, n % 10);
}

void displaySetTimeBytes(uint8_t tens_byte, uint8_t ones_byte);

// #ifdef __cplusplus
// }
// #endif
