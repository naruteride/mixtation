#pragma once

#include <stdint.h>

// 모노 루프를 읽은 뒤에만 적용한다. 저장된 원음은 바뀌지 않는다.
class Echo {
 public:
  static constexpr uint32_t frames = 44100 / 4;

  void begin(int16_t *buffer) {
    line = buffer;
    reset();
  }

  void reset() {
    cursor = filled = 0;
  }

  unsigned percent() const {
    return (gain * 100 + maxGain / 2) / maxGain;
  }

  void process(int16_t stereo[][2], uint32_t count, int knob) {
    // 노브 양 끝의 흔들림을 무시하고, 최대에서도 메아리가 매번 줄어들게 한다.
    const int target = knob <= 96 ? 0 : knob >= 4000 ? maxGain
                                                  : (knob - 96) * maxGain / (4000 - 96);
    if (gain == 0 && target == 0) return;
    for (uint32_t i = 0; i < count; ++i) {
      // 급하게 돌려도 이득이 한 번에 바뀌지 않도록 약 65 ms에 걸쳐 이동한다.
      if (gain < target) ++gain;
      else if (gain > target) --gain;
      if (gain == 0) {
        reset();
        return;
      }
      const int delayed = filled == frames ? line[cursor] : 0;
      int out = stereo[i][0] + delayed * gain / 4096;
      if (out > 32767) out = 32767;
      if (out < -32768) out = -32768;
      line[cursor] = stereo[i][0] = stereo[i][1] = int16_t(out);
      if (filled < frames) ++filled;
      if (++cursor == frames) cursor = 0;
    }
  }

 private:
  static constexpr int maxGain = 2867;  // 0.70 × 4096
  int16_t *line = nullptr;
  uint32_t cursor = 0, filled = 0;
  int gain = 0;
};
