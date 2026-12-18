#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <util/atomic.h>

namespace Turntable {
constexpr bool reverse = false;  // TurntableCheck의 1은 false, 2는 true
constexpr uint8_t coils = 0x3C;  // UNO PB2~PB5 = D10~D13. D8과 D9는 키패드용

inline void begin() {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR1B = 0;
    TIMSK1 = 0;
    TCCR1A = 0;  // D9, D10에 하드웨어 PWM을 출력하지 않는다.
    OCR1A = F_CPU / 512UL - 1;
    PORTB &= ~coils;
    DDRB |= coils;
  }
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(800, true);  // 버스 오류 시 한 스텝(1953 µs) 안에 TWI 복구
}

inline void setRunning(bool run) {
  if (run == bool(TIMSK1 & _BV(OCIE1A))) return;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (run) {
      TCNT1 = 0;
      TIFR1 = _BV(OCF1A);
      TIMSK1 = _BV(OCIE1A);
      TCCR1B = _BV(WGM12) | _BV(CS10);  // 16 MHz / 31250 = 초당 512 하프스텝
    } else {
      TCCR1B = 0;
      TIMSK1 = 0;
      PORTB &= ~coils;
    }
  }
}

inline int readAngle() {
  constexpr uint8_t sensor = 0x36;
  Wire.clearWireTimeoutFlag();
  Wire.beginTransmission(sensor);
  Wire.write(0x0B);  // STATUS, RAW ANGLE 상위와 하위 바이트
  if (Wire.endTransmission(false) || Wire.requestFrom(sensor, uint8_t(3)) != 3 ||
      Wire.getWireTimeoutFlag()) return -1;
  const uint8_t status = Wire.read();
  const int upper = Wire.read() & 15;
  const int angle = (upper << 8) | Wire.read();
  if (status & 0x08) return -2;  // 자석이 너무 가까움
  if (!(status & 0x20) || (status & 0x10)) return -3;  // 자석이 없거나 멂
  return angle;
}
}  // namespace Turntable

ISR(TIMER1_COMPA_vect) {
  static constexpr uint8_t phases[] = {1, 3, 2, 6, 4, 12, 8, 9};
  static uint8_t phase = 0;
  PORTB = (PORTB & ~Turntable::coils) | (phases[phase] << 2);
  phase = (phase + (Turntable::reverse ? 7 : 1)) & 7;
}
