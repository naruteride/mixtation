#include <ESP_I2S.h>

// XIAO_ESP32C5, PSRAM Enabled. D8, D9, D10 → PCM5102A BCK, LCK, DIN
struct Sample {
  const int16_t *pcm;
  uint32_t count;
};
extern "C" const Sample KICK, SNARE, HAT, BASS, STAB, LASER, BELL;

constexpr int rate = 44100;
constexpr int frames = rate * 8;
constexpr int blockFrames = rate / 100;
I2SClass audio;
int16_t *beat;
int16_t stereo[blockFrames][2];

void stopWithError(const char *message) {
  digitalWrite(LED_BUILTIN, HIGH);
  for (;;) {
    Serial.println(message);
    delay(1000);
  }
}

void prepareBuffer() {
  beat = static_cast<int16_t *>(ps_malloc(frames * sizeof(int16_t)));
  if (!beat) stopWithError("PSRAM 할당 실패. Tools > PSRAM > Enabled 확인");

  // 8초 분량 전체를 먼저 쓴 뒤 읽어 확인한다.
  for (int i = 0; i < frames; ++i) beat[i] = int16_t(i ^ (i >> 16));
  for (int i = 0; i < frames; ++i) {
    if (beat[i] != int16_t(i ^ (i >> 16))) stopWithError("PSRAM 읽기 오류");
    beat[i] = 0;
  }
}

// 한 칸은 0.25초. 두 샘플의 중간값을 넣어 44,100 Hz로 변환한다.
void addHit(const Sample &sound, int step) {
  int pos = step * (rate / 4);
  for (uint32_t i = 0; i < sound.count && pos + 1 < frames; ++i) {
    const int a = sound.pcm[i];
    const int b = i + 1 < sound.count ? sound.pcm[i + 1] : 0;
    beat[pos++] += a / 40;
    beat[pos++] += (a + b) / 80;
  }
}

void makeBeat() {
  for (int step = 0; step < 32; step += 2) {
    addHit(KICK, step);
    if (step % 4 == 2) addHit(SNARE, step);
    if (step >= 8) addHit(HAT, step + 1);
  }
  for (int step = 9; step < 32; step += 4) addHit(BASS, step);
  addHit(STAB, 17);
  addHit(STAB, 20);
  addHit(LASER, 25);
  addHit(BELL, 29);
}

void sendBlock() {
  if (audio.write(stereo, sizeof(stereo)) != sizeof(stereo)) {
    stopWithError("I2S 전송 실패");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  prepareBuffer();
  makeBeat();
  audio.setPins(D8, D9, D10);
  if (!audio.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    stopWithError("I2S 초기화 실패");
  }
  // 처음 전송할 때 비어 있는 버퍼를 무음으로 채운 뒤 시간을 잰다.
  for (int i = 0; i < 5; ++i) sendBlock();
}

void loop() {
  const uint32_t started = millis();
  for (int pos = 0; pos < frames; pos += blockFrames) {
    digitalWrite(LED_BUILTIN, pos % (rate / 2) < rate / 20 ? LOW : HIGH);
    for (int i = 0; i < blockFrames; ++i) {
      stereo[i][0] = stereo[i][1] = beat[pos + i];
    }
    sendBlock();
  }
  const uint32_t elapsed = millis() - started;
  if (Serial) {
    Serial.printf("PSRAM %u KB 읽기/쓰기 정상 / 루프 %u ms\n", ESP.getPsramSize() / 1024, elapsed);
  }
}
