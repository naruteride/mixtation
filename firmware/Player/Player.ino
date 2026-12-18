#include <ESP_I2S.h>
#include "Echo.h"
#include "HandFilter.h"
#include "Looper.h"
#include "PlatterInput.h"

// XIAO_ESP32C5, PSRAM과 USB CDC On Boot 활성화.
// D0 ← ECHO 가변저항 가운데 핀. 양 끝은 GND와 3V3.
// D2 → 220 Ω → 수동 부저 S.
// D7 ← UNO D1 분압기. D8, D9, D10 → PCM5102A BCK, LCK, DIN.
extern "C" const Sample pads[12];
Sample sounds[12];
Looper looper;
Echo echo;
HandFilter handFilter;
PlatterInput platter;
static_assert(Echo::frames * 4 == Looper::rate, "Echo delay must be 250 ms");
I2SClass audio;
int16_t stereo[Looper::block][2];
uint32_t lastSignal, lastHit;
bool connected = false;

class LaserBuzzer {
 public:
  void begin() {
    ready = ledcAttach(D2, 2500, 10);
  }

  void stop() {
    pending = 0;
    step = steps + 1;
    if (ready) ready = ledcWrite(D2, 0);
  }

  void update(bool laser) {
    if (!ready) return;
    // ESP_I2S의 240프레임 DMA 버퍼 6개 중 방금 쓴 블록 앞에 5개가 있다.
    pending = (pending << 1) | laser;
    if (pending & (1u << 5)) step = 0;
    if (step > steps) return;
    if (step == steps) {
      ready = ledcWrite(D2, 0);
      ++step;
      return;
    }
    const unsigned hz = 2500 - 1000 * step / (steps - 1);
    if (!ledcWriteTone(D2, hz)) {
      stop();
      ready = false;
      return;
    }
    if (step == 0) ++hits;
    ++step;
  }

  bool ready = false;
  unsigned hits = 0;

 private:
  // 한 블록마다 음높이를 바꿔 약 0.1초 동안 2500 Hz에서 1500 Hz로 내린다.
  static constexpr unsigned steps = (Looper::rate / 10 + Looper::block / 2) / Looper::block;
  uint8_t pending = 0;
  unsigned step = steps + 1;
};

LaserBuzzer buzzer;

void stopWithError(const char *message) {
  buzzer.stop();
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
  enum Field { Idle, Key, Tens, Ones, Disc };
  static Field field = Idle;
  static unsigned tens = 0;
  static uint32_t packetAt = 0;
  for (int n = 0; n < 32 && Serial1.available(); ++n) {
    const int c = Serial1.read();
    // #NN은 거리(cm), @ 다음 한 글자는 키패드 명령이다.
    if (c == '#' || c == '@' || c == '~') {
      field = c == '#' ? Tens : c == '@' ? Key : Disc;
      if (field == Disc) platter.start();
      packetAt = now;
      continue;
    }
    if (now - packetAt >= 30) field = Idle;
    if (field == Disc && c != '!') {
      if (!platter.read(c, now)) field = Idle;
      continue;
    }
    if (c >= '0' && c <= '9') {
      if (field == Tens) {
        tens = (c - '0') * 10;
        field = Ones;
      } else {
        if (field == Ones) handFilter.measure(tens + (c - '0'), now);
        field = Idle;
      }
      continue;
    }
    const bool command = field == Key && ((c >= 'A' && c <= 'L') ||
        c == 'P' || c == 'S' || c == 'R' || c == 'r' || c == 'U' || c == 'X');
    field = Idle;
    if (!command && c != '!') continue;
    connected = true;
    lastSignal = now;
    if (!command) continue;
    const bool wasPlaying = looper.playing();
    if (c >= 'A' && c <= 'L') {
      looper.setRate(platter.rate(now, wasPlaying && looper.started()));
      lastHit = now;
    }
    looper.command(c, now);
    if (c == 'X' || looper.playing() != wasPlaying) {
      platter.reset();
      looper.setRate(65536);
    }
    if (c == 'X' || c == 'U' || looper.playing() != wasPlaying) {
      echo.reset();
      handFilter.resetAudio();
      buzzer.stop();
    }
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
  buzzer.begin();
}

void loop() {
  static uint32_t lastReport = 0;
  const uint32_t now = millis();
  readController(now);
  const bool moving = looper.playing() && looper.started();
  const int32_t speed = platter.rate(now, moving);
  looper.setRate(speed);
  const bool laser = looper.render(stereo, now);
  const int knob = analogRead(D0);
  echo.process(stereo, Looper::block, knob);
  handFilter.process(stereo, Looper::block, now);
  // L은 기존 음량 유지. R은 10 kΩ과 적색 LED를 거치는 DRIVE 전용 역상 출력.
  for (auto &frame : stereo) {
    const int right = -40 * int(frame[0]);
    frame[1] = int16_t(right < -32768 ? -32768 : right > 32767 ? 32767 : right);
  }
  if (audio.write(stereo, sizeof(stereo)) != sizeof(stereo)) {
    stopWithError("I2S 전송 실패");
  }
  buzzer.update(laser);
  static unsigned lastEcho = 0, lastDistance = 0;
  const unsigned level = echo.percent();
  const unsigned cm = handFilter.centimeters();
  const bool changed = level != lastEcho || cm != lastDistance;
  if (Serial && now - lastReport >= (changed ? 250u : 2000u)) {
    lastReport = now;
    lastEcho = level;
    lastDistance = cm;
    const char *state = !looper.playing() ? "일시 정지" : looper.started() ? "재생" : "첫 입력 대기";
    char range[12] = "--";
    if (cm) snprintf(range, sizeof(range), "%u cm", cm);
    Serial.printf("UNO %s / %s / 입력 %u개 / 위치 %u ms / 모터 %s / AS5600 %s (%d) / 속도 %ld%% / 거리 %s / LPF %u%% / ECHO %u%% / D0 %d / 부저 %s%u회 / PSRAM %u KB\n",
                  connected ? "연결됨" : "신호 대기", state, unsigned(looper.size()),
                  unsigned(looper.position() * 1000 / Looper::rate), moving ? "구동 요청" : "정지 요청",
                  platter.status(), platter.angle(), long(speed * 100 / 65536), range, handFilter.percent(),
                  level, knob, buzzer.ready ? "" : "오류 ", buzzer.hits, ESP.getPsramSize() / 1024);
  }
}
