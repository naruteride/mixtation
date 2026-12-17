#include <ESP_I2S.h>
#include <math.h>

// XIAO ESP32-C5 D8, D9, D10 → PCM5102A BCK, LCK, DIN
I2SClass audio;
constexpr uint32_t rate = 44100;
constexpr int blockFrames = rate / 100;  // 10 ms
constexpr int noteFrames = 20 * blockFrames;
constexpr int fadeFrames = rate / 200;
constexpr float notes[] = {523.25f, 659.25f, 783.99f};
int16_t tones[3][noteFrames];
int16_t samples[blockFrames][2];

void stopWithError(const char *message) {
  digitalWrite(LED_BUILTIN, HIGH);
  for (;;) {
    Serial.println(message);
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  // I2S를 시작하기 전에 세 음을 한 번만 계산한다. 외부 PSRAM은 필요 없다.
  for (int note = 0; note < 3; ++note) {
    for (int n = 0; n < noteFrames; ++n) {
      const int edge = min(n, noteFrames - 1 - n);
      const float gain = min(edge, fadeFrames) / float(fadeFrames);
      tones[note][n] = int16_t(1200.0f * gain * sinf(6.2831853f * notes[note] * n / rate));
    }
    delay(1);
  }
  audio.setPins(D8, D9, D10);
  if (!audio.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    stopWithError("I2S 초기화 실패");
  }
}

void loop() {
  const uint32_t started = millis();
  // 2초마다 도, 미, 솔. 쉬는 동안에도 DAC에 무음 데이터를 보낸다.
  for (int block = 0; block < 200; ++block) {
    const int note = block / 30;
    const int offset = (block % 30) * blockFrames;
    const bool playing = note < 3 && offset < noteFrames;
    digitalWrite(LED_BUILTIN, playing ? LOW : HIGH);
    for (int i = 0; i < blockFrames; ++i) {
      const int16_t value = playing ? tones[note][offset + i] : 0;
      samples[i][0] = samples[i][1] = value;
    }
    if (audio.write(samples, sizeof(samples)) != sizeof(samples)) {
      stopWithError("I2S 전송 실패");
    }
  }
  if (Serial) {
    const uint32_t elapsed = millis() - started;
    Serial.print("I2S 주기 ");
    Serial.print(elapsed);
    Serial.print(" ms / PSRAM ");
    Serial.print(ESP.getPsramSize() / 1024);
    Serial.println(" KB");
  }
}
