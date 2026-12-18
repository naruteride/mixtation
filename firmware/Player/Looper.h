#pragma once

#include <stdint.h>
#include <string.h>

struct Sample {
  const int16_t *pcm;
  uint32_t frames;
};

class Looper {
 public:
  static constexpr uint32_t rate = 44100;
  static constexpr uint32_t length = rate * 8;
  static constexpr uint32_t block = 240;
  static constexpr uint16_t capacity = 256;
  static_assert(length % block == 0, "Loop must contain whole audio blocks");

  void begin(const Sample *bank, int16_t *buffer) {
    sounds = bank;
    track = buffer;
  }

  bool playing() const { return running; }
  bool started() const { return active; }
  uint16_t size() const { return count; }
  uint32_t position() const { return head; }

  // Q16 단위. 65536은 정상 재생, 0은 정지, 음수는 역재생이다.
  void setRate(int32_t speedQ16) {
    speed = speedQ16 < -4 * unity ? -4 * unity : speedQ16 > 4 * unity ? 4 * unity : speedQ16;
  }

  void command(char c, uint32_t now) {
    if (c >= 'A' && c <= 'L') {
      const auto key = uint8_t(c - 'A');
      if (!running || speed <= 0 || count == capacity) {
        preview = sounds[key];
        previewLaser = key == laserKey;
      } else {
        hits[count++] = {head, key};
        active = true;
        ++revision;
      }
      return;
    }
    switch (c) {
      case 'P':
        running = rolling = false;
        break;
      case 'S':
        if (!running) {
          preview = {};
          previewLaser = false;
        }
        running = true;
        break;
      case 'U':
        if (count) {
          --count;
          ++revision;
        }
        break;
      case 'X':
        head = fraction = writeIndex = count = 0;
        memset(recent, 0, sizeof(recent));
        memset(recentLaser, 0, sizeof(recentLaser));
        active = rolling = false;
        preview = {};
        previewLaser = false;
        ++revision;
        break;
      case 'R':
        if (running && active && speed && !rolling) captureRoll();
        lastRoll = now;
        break;
      case 'r':
        rolling = false;
        break;
    }
  }

  // 실제 출력하는 블록에서 레이저 음이 시작될 때만 true를 반환한다.
  bool render(int16_t stereo[block][2], uint32_t now) {
    const bool advance = running && active && speed;
    if (rolling && now - lastRoll >= 350) rolling = false;
    const bool direct = advance && speed == unity && !fraction && head % block == 0;
    if (direct) prepare(head);
    if (advance) {
      memmove(recentLaser + 1, recentLaser, sizeof(recentLaser) - sizeof(bool));
      recentLaser[0] = crossesLaser();
    }
    bool laser = previewLaser || (advance && !rolling && recentLaser[0]);
    previewLaser = false;
    for (uint32_t i = 0; i < block; ++i) {
      int out = 0;
      if (advance) {
        out = direct ? track[head + i] : readFrame();
        recent[writeIndex++] = out;
        if (writeIndex == rollFrames) writeIndex = 0;
      }
      if (advance && rolling) {
        // 0.25초는 블록의 정수배가 아니므로 캡처 끝에서 거꾸로 센다.
        const uint32_t remaining = rollFrames - rollIndex;
        if (remaining % block == 0) laser |= rollLaser[remaining / block - 1];
        out = roll[rollIndex++];
        if (rollIndex == rollFrames) rollIndex = 0;
      }
      if (preview.frames) {
        out += *preview.pcm++;
        --preview.frames;
      }
      stereo[i][0] = stereo[i][1] = clip(out);
    }
    if (direct) {
      head += block;
      if (head == length) head = 0;
    }
    return laser;
  }

 private:
  struct Hit {
    uint32_t at;
    uint8_t key;
  };
  static constexpr uint32_t rollFrames = rate / 4;
  static constexpr uint8_t laserKey = 'G' - 'A';
  static constexpr int32_t unity = 1 << 16;
  const Sample *sounds = nullptr;
  int16_t *track = nullptr;
  Hit hits[capacity];
  uint16_t count = 0;
  Sample preview = {};
  bool previewLaser = false;
  bool recentLaser[rollFrames / block] = {}, rollLaser[rollFrames / block] = {};
  bool running = true, active = false, rolling = false;
  uint32_t head = 0, writeIndex = 0, rollIndex = 0, lastRoll = 0;
  int32_t speed = unity;
  uint16_t fraction = 0;
  int16_t recent[rollFrames] = {}, roll[rollFrames];
  uint32_t revision = 1, rendered[length / block] = {};

  static int16_t clip(int value) {
    if (value > 32767) return 32767;
    if (value < -32768) return -32768;
    return int16_t(value);
  }

  // 앞으로 레이저 시작점을 지날 때만 부저를 한 번 울린다.
  bool crossesLaser() const {
    if (speed <= 0) return false;
    const uint32_t frames = (fraction + speed * block) >> 16;
    for (uint16_t i = 0; i < count; ++i) {
      if (hits[i].key != laserKey) continue;
      const uint32_t at = hits[i].at;
      if ((at >= head ? at : at + length) - head < frames) return true;
    }
    return false;
  }

  // 정수 위치와 소수부를 분리해 32비트로 양방향 보간한다.
  int16_t readFrame() {
    prepare(head);
    int32_t out = track[head];
    if (fraction) {
      const uint32_t next = head + 1 == length ? 0 : head + 1;
      prepare(next);
      out = (out * (unity - fraction) + track[next] * fraction) >> 16;
    }
    const int32_t phase = fraction + speed;
    fraction = uint16_t(phase);
    int32_t pos = int32_t(head) + (phase >> 16);
    if (pos < 0) pos += length;
    if (pos >= int32_t(length)) pos -= length;
    head = pos;
    return out;
  }

  // 스크래치가 건너뛴 블록도 처음 읽기 전에 합성한다.
  void prepare(uint32_t frame) {
    const uint32_t index = frame / block;
    if (rendered[index] == revision) return;
    const uint32_t start = index * block;
    int32_t sum[block] = {};
    for (uint16_t i = 0; i < count; ++i) {
      const Hit &hit = hits[i];
      const Sample &s = sounds[hit.key];
      // 스크래치 후에는 음원이 블록 중간에서 시작할 수 있다.
      const uint32_t first = hit.at - start;
      if (first < block) {
        for (uint32_t j = 0; j < block - first && j < s.frames; ++j) sum[first + j] += s.pcm[j];
      }
      const uint32_t offset = (start > hit.at ? start : start + length) - hit.at;
      if (offset >= s.frames) continue;
      const uint32_t n = s.frames - offset < block ? s.frames - offset : block;
      for (uint32_t j = 0; j < n; ++j) sum[j] += s.pcm[offset + j];
    }
    for (uint32_t i = 0; i < block; ++i) track[start + i] = clip(sum[i]);
    rendered[index] = revision;
  }

  // 역재생 중에도 실제로 지나온 0.25초를 같은 순서로 반복한다.
  void captureRoll() {
    const uint32_t tail = rollFrames - writeIndex;
    memcpy(roll, recent + writeIndex, tail * sizeof(int16_t));
    memcpy(roll + tail, recent, writeIndex * sizeof(int16_t));
    memcpy(rollLaser, recentLaser, sizeof(rollLaser));
    rolling = true;
    rollIndex = 0;
  }
};
