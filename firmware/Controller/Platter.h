#pragma once

#include <stdint.h>

// 4096카운트 / 8초 / 32회 = 측정 한 번에 16카운트.
class Platter {
 public:
  static constexpr uint32_t periodUs = 31250;
  static constexpr uint8_t idle = 4, checking = 5, center = 128, normal = 16;

  void reset() {
    previous = -1;
    direction = travel = ticks = 0;
  }

  uint8_t measure(int angle, bool running) {
    if (angle < 0 || !running) {
      reset();
      return angle < 0 ? -angle : idle;
    }
    const int last = previous;
    previous = angle;
    if (last < 0) return checking;
    int delta = angle - last;
    if (delta > 2048) delta -= 4096;
    if (delta < -2048) delta += 4096;

    // 한 바퀴가 7~9초인 경우에만 모터가 도는 쪽을 정방향으로 채택한다.
    // 센서가 뒤집혀 있거나 자석이 아직 고정되지 않아도 원음은 재생한다.
    if (!direction) {
      ++ticks;
      if (delta < -28 || delta > 28 || (delta > -4 && delta < 4) ||
          travel * int32_t(delta) < 0 || ticks > 288) {
        travel = ticks = 0;
        return checking;
      }
      travel += delta;
      if (travel > -4096 && travel < 4096) return checking;
      if (ticks >= 224) direction = travel > 0 ? 1 : -1;
      travel = ticks = 0;
      return direction ? center + normal : checking;
    }

    delta *= direction;
    if (delta < -96 || delta > 96) {
      reset();
      return checking;
    }
    // 정지 시 자석 떨림과 자동 회전 중 기어 편차를 제거한다.
    if (delta >= -2 && delta <= 2) delta = 0;
    if (delta >= 11 && delta <= 21) delta = normal;
    if (delta > 64) delta = 64;
    if (delta < -64) delta = -64;
    return center + delta;
  }

 private:
  int previous = -1, direction = 0, travel = 0;
  uint16_t ticks = 0;
};
