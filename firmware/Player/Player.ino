#include <ESP_I2S.h>
#include "Echo.h"
#include "Looper.h"

// XIAO_ESP32C5, PSRAM과 USB CDC On Boot 활성화.
// D0 ← ECHO 가변저항 가운데 핀. 양 끝은 GND와 3V3.
// D7 ← UNO D1 분압기. D8, D9, D10 → PCM5102A BCK, LCK, DIN.
extern "C" const Sample pads[12];
Sample sounds[12];
Looper looper;
Echo echo;
static_assert(Echo::frames * 4 == Looper::rate, "Echo delay must be 250 ms");
I2SClass audio;
int16_t stereo[Looper::block][2];
uint32_t lastSignal, lastHit;
bool connected = false;

void stopWithError(const char *message) {
  digitalWrite(LED_BUILTIN, HIGH);
  for (;;) {
    Serial.println(message);
    delay(1000);
  }
}

void prepareSounds() {
  auto *track = static_cast<int16_t *>(ps_malloc(Looper::length * sizeof(int16_t)));
  if (!track) stopWithError("루프 할당 실패. PSRAM 설정 확인");
  // 22,050 Hz 모노 음원을 한 번만 보간한다. 음량은 PadPlayer와 같다.
  for (int key = 0; key < 12; ++key) {
    const Sample &src = pads[key];
    auto *pcm = static_cast<int16_t *>(ps_malloc(2 * src.frames * sizeof(int16_t)));
    if (!pcm) stopWithError("음원 할당 실패");
    for (uint32_t i = 0; i < src.frames; ++i) {
      const int a = src.pcm[i];
      const int b = i + 1 < src.frames ? src.pcm[i + 1] : 0;
      pcm[2 * i] = a / 32;
      pcm[2 * i + 1] = (a + b) / 64;
    }
    sounds[key] = {pcm, 2 * src.frames};
  }
  looper.begin(sounds, track);
  auto *line = static_cast<int16_t *>(ps_malloc(Echo::frames * sizeof(int16_t)));
  if (!line) stopWithError("ECHO 할당 실패");
  echo.begin(line);
}

void readController(uint32_t now) {
  static bool prefix = false;
  for (int n = 0; n < 32 && Serial1.available(); ++n) {
    const int c = Serial1.read();
    const bool command = prefix && ((c >= 'A' && c <= 'L') ||
        c == 'P' || c == 'S' || c == 'R' || c == 'r' || c == 'U' || c == 'X');
    prefix = c == '@';
    if (!command && c != '!') continue;
    connected = true;
    lastSignal = now;
    if (!command) continue;
    const bool wasPlaying = looper.playing();
    looper.command(c, now);
    if (c == 'X' || c == 'U' || looper.playing() != wasPlaying) echo.reset();
    if (c >= 'A' && c <= 'L') lastHit = now;
  }
  if (now - lastSignal > 2500) connected = false;
  const bool light = connected ? now - lastHit < 100 : now % 1000 < 150;
  digitalWrite(LED_BUILTIN, light ? LOW : HIGH);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  prepareSounds();
  analogReadResolution(12);
  analogRead(D0);
  analogSetPinAttenuation(D0, ADC_11db);
  Serial1.begin(9600, SERIAL_8N1, D7, -1);
  if (!Serial1) stopWithError("D7 UART 초기화 실패");
  Serial1.setRxFIFOFull(1);
  audio.setPins(D8, D9, D10);
  if (!audio.begin(I2S_MODE_STD, Looper::rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    stopWithError("I2S 초기화 실패");
  }
}

void loop() {
  static uint32_t lastReport = 0;
  const uint32_t now = millis();
  readController(now);
  looper.render(stereo, now);
  const int knob = analogRead(D0);
  echo.process(stereo, Looper::block, knob);
  if (audio.write(stereo, sizeof(stereo)) != sizeof(stereo)) {
    stopWithError("I2S 전송 실패");
  }
  static unsigned lastEcho = 0;
  const unsigned level = echo.percent();
  if (Serial && (now - lastReport >= 2000 || (level != lastEcho && now - lastReport >= 250))) {
    lastReport = now;
    lastEcho = level;
    const char *state = !looper.playing() ? "일시 정지" : looper.started() ? "재생" : "첫 입력 대기";
    Serial.printf("UNO %s / %s / 입력 %u개 / 위치 %u ms / ECHO %u%% / D0 %d / PSRAM %u KB\n",
                  connected ? "연결됨" : "신호 대기", state, unsigned(looper.size()),
                  unsigned(looper.position() * 1000 / Looper::rate), level, knob, ESP.getPsramSize() / 1024);
  }
}
