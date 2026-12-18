#pragma once

#include <stdint.h>

class HandFilter {
 public:
  // #00은 반사파 없음. 최근 세 값의 중앙값으로 한 번씩 튀는 측정을 거른다.
  void measure(unsigned cm, uint32_t now) {
    if (cm == 1 || cm > 50) return;
    lastPacket = now;
    const unsigned next = cm ? cm : missing;
    const unsigned low = older < previous ? older : previous;
    const unsigned high = older > previous ? older : previous;
    distance = next < low ? low : next > high ? high : next;
    older = previous;
    previous = next;
  }

  unsigned centimeters() const { return distance == missing ? 0 : distance; }

  unsigned percent() const {
    return (farCm - controlDistance()) * 100 / (farCm - nearCm);
  }

  void resetAudio() {
    first = second = 0;
  }

  void process(int16_t stereo[][2], uint32_t frames, uint32_t now) {
    if (now - lastPacket >= 250) older = previous = distance = missing;
    const int range = farCm - nearCm;
    const int x = controlDistance() - nearCm;
    const int target = 26 + (unity - 26) * x * x / (range * range);

    // 두 번 걸러 고음을 줄인다. 44.1 kHz에서 최대 변화에 약 44 ms가 걸린다.
    for (uint32_t i = 0; i < frames; ++i) {
      if (i % 4 == 0) {
        if (alpha < target) ++alpha;
        else if (alpha > target) --alpha;
      }
      const int input = int(stereo[i][0]) * 32;
      first += (input - first) * alpha / unity;
      second += (first - second) * alpha / unity;
      stereo[i][0] = stereo[i][1] = int16_t(second / 32);
    }
  }

 private:
  static constexpr unsigned nearCm = 5, farCm = 30, missing = 51;
  static constexpr int unity = 512;  // 이 값에서는 원음 그대로 출력한다.
  unsigned older = missing, previous = missing, distance = missing;
  uint32_t lastPacket = 0;
  int first = 0, second = 0, alpha = unity;

  unsigned controlDistance() const {
    if (distance <= nearCm) return nearCm;
    return distance >= farCm ? farCm : distance;
  }
};
