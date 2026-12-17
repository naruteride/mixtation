#include <ESP_I2S.h>
#include <driver/gpio.h>

// XIAO_ESP32C5, USB CDC On Boot와 PSRAM은 Enabled.
// UNO D1 → 분압기 → D7. PCM5102A BCK, LCK, DIN → D8, D9, D10.
struct Sample {
  const int16_t *pcm;
  uint32_t frames;
};
extern "C" const Sample pads[12];
const char *const names[] = {
  "킥", "스네어", "하이햇", "베이스",
  "에어혼", "덥 사이렌", "레이저", "코드 스탭",
  "라이저", "서브 드롭", "리버스 심벌", "카우벨"
};

I2SClass audio;
Sample sounds[12];
Sample voices[8] = {};
constexpr int blockFrames = 240;
int16_t stereo[blockFrames][2];
uint32_t lastSignal, lastHit, hitCount;
bool connected = false;
volatile uint32_t fallingEdges = 0;

// 수신 문자가 깨져도 D7에 신호가 들어오는지는 따로 확인한다.
void ARDUINO_ISR_ATTR countEdge() {
  fallingEdges = fallingEdges + 1;
}

void stopWithError(const char *message) {
  digitalWrite(LED_BUILTIN, HIGH);
  for (;;) {
    Serial.println(message);
    delay(1000);
  }
}

void prepareSounds() {
  // 재생 전 한 번만 22,050 Hz → 44,100 Hz로 보간한다.
  for (int key = 0; key < 12; ++key) {
    const Sample &src = pads[key];
    auto *pcm = static_cast<int16_t *>(ps_malloc(2 * src.frames * sizeof(int16_t)));
    if (!pcm) stopWithError("PSRAM 할당 실패");
    for (uint32_t i = 0; i < src.frames; ++i) {
      const int a = src.pcm[i];
      const int b = i + 1 < src.frames ? src.pcm[i + 1] : 0;
      pcm[2 * i] = a / 32;
      pcm[2 * i + 1] = (a + b) / 64;
    }
    sounds[key] = {pcm, 2 * src.frames};
  }
}

void playPad(int key) {
  // 빈 자리가 없으면 끝나기 가장 가까운 음부터 교체한다.
  Sample *slot = &voices[0];
  for (auto &voice : voices) {
    if (voice.frames < slot->frames) slot = &voice;
  }
  *slot = sounds[key];
  ++hitCount;
  lastHit = millis();
  if (Serial) Serial.printf("%d번 %s\n", key + 1, names[key]);
}

void readPads() {
  static bool prefix = false;
  static uint32_t lastReport = 0, previousEdges = 0, bytesRead = 0;
  static int lastByte = 0;
  for (int n = 0; n < 32 && Serial1.available(); ++n) {
    const int c = Serial1.read();
    if (c < 0) break;
    ++bytesRead;
    lastByte = c;
    const bool hit = prefix && c >= 'A' && c <= 'L';
    prefix = c == '@';
    if (c != '!' && !hit) continue;
    lastSignal = millis();
    connected = true;
    if (hit) playPad(c - 'A');
  }
  const uint32_t now = millis();
  if (now - lastSignal > 2500) connected = false;
  const bool light = connected ? (hitCount && now - lastHit < 100) : (now % 1000 < 150);
  digitalWrite(LED_BUILTIN, light ? LOW : HIGH);
  if (Serial && now - lastReport >= 3000) {
    lastReport = now;
    const uint32_t edges = fallingEdges;
    if (connected) {
      Serial.printf("UNO 연결됨 / 입력 %u회\n", hitCount);
    } else {
      // 대기 중에만 약한 풀다운을 걸어 외부에서 HIGH를 공급하는지 확인한다.
      const gpio_num_t rx = (gpio_num_t)D7;
      const int idle = gpio_get_level(rx);
      gpio_set_pull_mode(rx, GPIO_PULLDOWN_ONLY);
      delayMicroseconds(50);
      const int driven = gpio_get_level(rx);
      gpio_set_pull_mode(rx, GPIO_PULLUP_ONLY);
      Serial.printf("UNO 신호 대기 중 / D7 %d→%d / 하강 %u회 / 수신 %u바이트",
                    idle, driven, edges - previousEdges, bytesRead);
      if (bytesRead) Serial.printf(" / 마지막 0x%02X", lastByte);
      Serial.println();
    }
    previousEdges = edges;
    bytesRead = 0;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  prepareSounds();
  Serial1.begin(9600, SERIAL_8N1, D7, -1);
  if (!Serial1) stopWithError("D7 UART 초기화 실패");
  Serial1.setRxFIFOFull(1);
  attachInterrupt(D7, countEdge, FALLING);
  audio.setPins(D8, D9, D10);
  if (!audio.begin(I2S_MODE_STD, 44100, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    stopWithError("I2S 초기화 실패");
  }
}

void loop() {
  readPads();
  for (int i = 0; i < blockFrames; ++i) {
    int sum = 0;
    for (auto &voice : voices) {
      if (!voice.frames) continue;
      sum += *voice.pcm++;
      --voice.frames;
    }
    stereo[i][0] = stereo[i][1] = sum;
  }
  if (audio.write(stereo, sizeof(stereo)) != sizeof(stereo)) {
    stopWithError("I2S 전송 실패");
  }
}
