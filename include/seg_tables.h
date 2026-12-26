#pragma once
#include <stdint.h>

// 74HC164 output -> сегмент:
//   TIME (U3): Q7=DP, Q6=D, Q5=F, Q4=B, Q3=E, Q2=G, Q1=C, Q0=A
//   MODE (U4): Q7=B,  Q6=D, Q5=C, Q4=G, Q3=F, Q2=E, Q1=A, Q0=—(нет)

const uint8_t SEG_TIME_DIGIT[10] = {
  0xBB, // 0
  0x12, // 1
  0x9D, // 2
  0x97, // 3
  0x36, // 4
  0xA7, // 5
  0xAF, // 6
  0x13, // 7
  0xBF, // 8
  0xB7, // 9
};
#define SEG_TIME_BLANK  0x00

// MODE: 0..9 = цифры, 10..16 = буквы/символы
#define MODE_IDX_P     10
#define MODE_IDX_E     11
#define MODE_IDX_R     12   // uppercase R (в 7-сег выглядит как P)
#define MODE_IDX_DASH  13
#define MODE_IDX_A     14
#define MODE_IDX_BLANK 15
#define MODE_IDX_r     16   // lowercase r (E+G) — для "Er"

const uint8_t SEG_MODE_CHAR[17] = {
  0xEE, // 0
  0xA0, // 1
  0xD6, // 2
  0xF2, // 3
  0xB8, // 4
  0x7A, // 5
  0x7E, // 6
  0xA2, // 7
  0xFE, // 8
  0xFA, // 9
  0x9E, // P
  0x5E, // E
  0x9E, // R (визуально = P, но оставляем для полноты)
  0x10, // -
  0xBE, // A
  0x00, // blank
  0x14, // r lowercase (E+G)
};

// LED-маска (шлётся в 74HC164 в LED-фазе)
#define LED_BIT_FOOT_CALF  0x01  // Q0 -> L1
#define LED_BIT_HEAT       0x02  // Q1 -> L4 anode (через R5 510Ω)
#define LED_BIT_CALF       0x10  // Q4 -> L2
#define LED_BIT_FOOT       0x20  // Q5 -> L3
#define LED_BIT_AUTO       0x40  // Q6 -> L6

// TIME-специфичные буквы (для «PU» / «PA» на TIME-индикаторе)
// Раскладка: Q7=DP, Q6=D, Q5=F, Q4=B, Q3=E, Q2=G, Q1=C, Q0=A
#define TIME_CHAR_P   0x3D   // A,B,E,F,G
#define TIME_CHAR_U   0xBA   // B,C,D,E,F
#define TIME_CHAR_A   0x3F   // A,B,C,E,F,G (если позже захотите «PA» вместо «PU»)