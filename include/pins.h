#pragma once

// ============================================================
// KZ 0477 Massager — Arduino Nano (ATmega328P)
// Pin map — после переразводки (D2 <-> D11)
// ============================================================

// ---------- 74HC164 shift register ----------
#define PIN_SR_DATA         5    // D5 -> R6 200Ω -> DSA/DSB
#define PIN_SR_CLK          6    // D6 -> R8 200Ω -> CP

// ---------- Common cathodes (дисплей + LEDs) ----------
#define PIN_DIG_TIME_10     7    // D7 -> R2 510Ω -> U3 CC_DIG2 (tens)
#define PIN_DIG_TIME_1      8    // D8 -> R1 510Ω -> U3 CC_DIG1 (ones)
#define PIN_DIG_MODE_10     9    // D9 -> R4 510Ω -> U4 CC_DIG2 (tens)
#define PIN_DIG_MODE_1      10   // D10 -> R3 510Ω -> U4 CC_DIG1 (ones)
#define PIN_LEDS_COM_GND    2    // D2 (переразводка!) -> R7 470Ω -> катоды L1/L2/L3/L6

// ---------- LED HEAT (катод L4) ----------
#define PIN_LED_HEAT        12   // D12 -> катод L4; анод L4 -> R5 510Ω -> Q1 74HC164

// ---------- Motors (Timer2, 7.8 кГц) ----------
#define PIN_PWM_FEET        3    // D3 = OC2B (Timer2) -> R18 200Ω -> Q3
#define PIN_PWM_CALVES      11   // D11 = OC2A (Timer2, переразводка!) -> R19 200Ω -> Q4

// ---------- Buzzer ----------
#define PIN_BUZZER          4    // D4 -> C2 1µF -> BZ1 -> +5V

// ---------- Heat opto ----------
#define PIN_HEAT_CTRL       A0   // A0 -> R15 510Ω -> U6 PC817 LED

// ---------- Buttons (active LOW) ----------
#define PIN_BTN_POWER       A1
#define PIN_BTN_HEATING     A2
#define PIN_BTN_MANUAL      A3
#define PIN_BTN_AUTO        A4

// ---------- Rotation sensors (только analogRead!) ----------
#define PIN_SENS_CALVES     A6   // A6 <- R23 1kΩ <- U9 ITR9608-F
#define PIN_SENS_FEET       A7   // A7 <- R22 1kΩ <- U8 ITR9608-F

// ---------- Sensor thresholds (гистерезис) ----------
#define SENS_THRESH_HIGH    700  // > 700 = "перекрыт" (~1023)
#define SENS_THRESH_LOW     350  // < 350 = "открыт"  (~92)