#include "motors.h"
#include "pins.h"
#include <Arduino.h>

void motorsInit() {
  pinMode(PIN_PWM_FEET,   OUTPUT); digitalWrite(PIN_PWM_FEET,   LOW);
  pinMode(PIN_PWM_CALVES, OUTPUT); digitalWrite(PIN_PWM_CALVES, LOW);

  uint8_t sreg = SREG;
  cli();
  TCCR2A = _BV(COM2A1) | _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);   // Fast PWM, non-inverting, mode 3
  TCCR2B = _BV(CS21);                                              // prescaler 8 -> 7.8125 kHz
  OCR2A  = 0;                                                       // CALVES (D11)
  OCR2B  = 0;                                                       // FEET   (D3)
  SREG = sreg;
  motorsStopAll(); 
}

void motorsSetDuty(MotorId m, uint8_t duty) {
  if (m == MOTOR_FEET) {
    // D3 = PD3 = OC2B
    if (duty == 0) {
      TCCR2A &= ~(_BV(COM2B1) | _BV(COM2B0));   // отключить compare output
      PORTD  &= ~_BV(PD3);                       // принудительно LOW
      OCR2B   = 0;
    } else {
      TCCR2A |= _BV(COM2B1);                     // non-inverting PWM
      TCCR2A &= ~_BV(COM2B0);
      OCR2B   = duty;
    }
  }
  else if (m == MOTOR_CALVES) {
    // D11 = PB3 = OC2A
    if (duty == 0) {
      TCCR2A &= ~(_BV(COM2A1) | _BV(COM2A0));
      PORTB  &= ~_BV(PB3);
      OCR2A   = 0;
    } else {
      TCCR2A |= _BV(COM2A1);
      TCCR2A &= ~_BV(COM2A0);
      OCR2A   = duty;
    }
  }
}

void motorsStopAll() {
  // Сначала отключаем compare, потом PORT — иначе на 1-тик снова проскочит
  TCCR2A &= ~(_BV(COM2A1) | _BV(COM2A0) | _BV(COM2B1) | _BV(COM2B0));
  PORTB  &= ~_BV(PB3);   // D11 LOW
  PORTD  &= ~_BV(PD3);   // D3  LOW
  OCR2A   = 0;
  OCR2B   = 0;
}
uint8_t motorsGetDuty(MotorId m) {
  return (m == MOTOR_FEET) ? OCR2B : OCR2A;
}

