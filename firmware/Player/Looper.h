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

  void command(char c, uint32_t now) {
    if (c >= 'A' && c <= 'L') {
      const auto key = uint8_t(c - 'A');
      if (!running || count == capacity) {
        preview = sounds[key];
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
        if (!running) preview = {};
        running = true;
        break;
      case 'U':
        if (count) {
          --count;
          ++revision;
        }
        break;
      case 'X':
        head = history = count = 0;
        active = rolling = false;
        preview = {};
        ++revision;
        break;
      case 'R':
        if (running && active && !rolling) captureRoll();
        lastRoll = now;
        break;
      case 'r':
        rolling = false;
        break;
    }
  }

  void render(int16_t stereo[block][2], uint32_t now) {
    const bool advance = running && active;
    if (rolling && now - lastRoll >= 350) rolling = false;
    if (advance && rendered[head / block] != revision) mixBlock();
    for (uint32_t i = 0; i < block; ++i) {
      int out = advance ? track[head + i] : 0;
      if (rolling) {
        out = roll[rollIndex++];
        if (rollIndex == rollFrames) rollIndex = 0;
      }
      if (preview.frames) {
        out += *preview.pcm++;
        --preview.frames;
      }
      stereo[i][0] = stereo[i][1] = clip(out);
    }
    if (advance) {
      head += block;
      if (head == length) head = 0;
      if (history < rollFrames) {
        history += block;
        if (history > rollFrames) history = rollFrames;
      }
    }
  }

 private:
  struct Hit {
    uint32_t at;
    uint8_t key;
  };
  static constexpr uint32_t rollFrames = rate / 4;
  const Sample *sounds = nullptr;
  int16_t *track = nullptr;
  Hit hits[capacity];
  uint16_t count = 0;
  Sample preview = {};
  bool running = true, active = false, rolling = false;
  uint32_t head = 0, history = 0, rollIndex = 0, lastRoll = 0;
  int16_t roll[rollFrames];
  uint32_t revision = 1, rendered[length / block] = {};

  static int16_t clip(int value) {
    if (value > 32767) return 32767;
    if (value < -32768) return -32768;
    return int16_t(value);
  }

  // 입력이 바뀐 뒤 처음 재생하는 블록만 다시 합성한다.
  void mixBlock() {
    int32_t sum[block] = {};
    for (uint16_t i = 0; i < count; ++i) {
      const Hit &hit = hits[i];
      const Sample &s = sounds[hit.key];
      // 8초 경계에 걸친 음의 뒷부분은 다음 바퀴 첫 블록부터 이어진다.
      const uint32_t offset = (head >= hit.at ? head : head + length) - hit.at;
      if (offset >= s.frames) continue;
      const uint32_t n = s.frames - offset < block ? s.frames - offset : block;
      for (uint32_t j = 0; j < n; ++j) sum[j] += s.pcm[offset + j];
    }
    for (uint32_t i = 0; i < block; ++i) track[head + i] = clip(sum[i]);
    rendered[head / block] = revision;
  }

  // ROLL 중에도 원래 루프는 진행한다. 직전 0.25초만 따로 보관한다.
  void captureRoll() {
    const uint32_t pad = rollFrames - history;
    const uint32_t tail = history > head ? history - head : 0;
    memset(roll, 0, pad * sizeof(int16_t));
    if (tail) memcpy(roll + pad, track + length - tail, tail * sizeof(int16_t));
    memcpy(roll + pad + tail, track + head - (history - tail), (history - tail) * sizeof(int16_t));
    rolling = true;
    rollIndex = 0;
  }
};
