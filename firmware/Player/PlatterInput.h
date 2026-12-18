#pragma once

#include <stdint.h>

// UNO가 보낸 ~각도(3)속도(2)검사값(1). 모두 16진수 한 자리씩 받는다.
class PlatterInput {
 public:
  void start() {
    data = digits = check = 0;
  }

  bool read(int c, uint32_t now) {
    const int n = c >= '0' && c <= '9' ? c - '0' :
                  c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (n < 0) return false;
    if (digits++ < 5) {
      check ^= n;
      data = (data << 4) | n;
      return true;
    }
    const uint8_t code = uint8_t(data);
    if (n == check && ((code >= 1 && code <= 5) || (code >= 64 && code <= 192))) {
      motion = code;
      raw = data >> 8;
      lastAt = now;
    }
    return false;
  }

  void reset() { motion = 0; }

  int32_t rate(uint32_t now, bool running) {
    if (now - lastAt >= (running ? 125u : 750u)) reset();
    // 시간 기준 재생은 1배속. 센서 추적 중 16카운트가 1배속이다.
    if (!running || motion < 64) return 65536;
    return (int32_t(motion) - 128) * 4096;
  }

  int angle() const { return motion >= 4 ? raw : -1; }
  const char *status() const {
    switch (motion) {
      case 0: return "수신 대기";
      case 1: return "배선 확인";
      case 2: return "자석 가까움";
      case 3: return "자석 미감지 또는 멂";
      case 4: return "대기";
      case 5: return "회전 확인 중";
      case 128: return "정지";
      case 144: return "정속";
      default: return motion < 128 ? "역회전" : "변속";
    }
  }

 private:
  uint32_t data = 0, lastAt = 0;
  uint16_t raw = 0;
  uint8_t digits = 0, check = 0, motion = 0;
};
