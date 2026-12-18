// UNO D1(TX) → 분압기 → XIAO D7(RX). 두 보드의 GND를 연결한다.
#include <util/atomic.h>
#include "Turntable.h"
#include "Platter.h"

constexpr uint8_t rows[] = {9, 8, 7, 6};
constexpr uint8_t cols[] = {5, 4, 3, 2};
constexpr uint8_t din = cols[3], clk = A2, cs = A3;
constexpr uint8_t trig = A0, echo = A1;
constexpr uint32_t sonarPeriodUs = 65000, echoTimeoutUs = 5000;
constexpr int8_t NONE = -1, MULTIPLE = -2;
constexpr int8_t PLAY = 12, ROLL = 13, UNDO = 14, CLEAR = 15;

int8_t first = 0, second = 3;  // 매트릭스 양쪽 위 모서리에 대응하는 키
int8_t held = NONE, litPad = NONE;
bool playing = true, started = false, cleared = false;
uint32_t pressedAt = 0, litAt = 0, lastRoll = 0, lastPing = 0;
uint8_t beat = 0;
Platter platter;

void sendCommand(char command) {
  Serial.write('@');
  Serial.write(command);
}

void heartbeat(uint32_t now) {
  Serial.write('!');
  sendCommand(playing ? 'S' : 'P');
  lastPing = now;
}

// ~ 다음에 각도 3자리, 상태 또는 속도 2자리, XOR 1자리를 16진수로 보낸다.
void sendPlatter(int angle, uint8_t motion) {
  constexpr char hex[] = "0123456789ABCDEF";
  const uint32_t packet = (uint32_t(angle < 0 ? 0 : angle) << 8) | motion;
  uint8_t check = 0;
  Serial.write('~');
  for (int shift = 16; shift >= 0; shift -= 4) {
    const uint8_t nibble = (packet >> shift) & 15;
    check ^= nibble;
    Serial.write(hex[nibble]);
  }
  Serial.write(hex[check]);
}

void scanPlatter() {
  static bool moving = false;
  static uint32_t sampledAt = micros();
  static uint16_t position = 0, partialUs = 0;
  const uint32_t now = micros();
  const bool run = playing && started;
  if (!started) position = partialUs = 0;
  if (run != moving) {
    moving = run;
    Turntable::setRunning(run);
    platter.reset();
    if (!run && started) partialUs = (now - sampledAt) % Platter::periodUs;
    sampledAt = run ? now - partialUs : now;
    if (run) return;
  } else {
    const uint32_t interval = run ? Platter::periodUs : 250000UL;
    if (now - sampledAt < interval) return;
    if (now - sampledAt >= 2 * interval) {
      sampledAt = now;
      platter.reset();
    } else {
      sampledAt += interval;
    }
  }
  const int angle = Turntable::readAngle();
  const uint8_t motion = platter.measure(angle, run);
  sendPlatter(angle, motion);
  if (run) {
    const int delta = motion <= Platter::checking ? Platter::normal : motion - Platter::center;
    position = (position + delta) & 4095;
    beat = (position >> 8) & 3;
  }
}

// UNO A1(PCINT9)의 두 에지를 잡아 키패드 스캔 중에도 ECHO 폭을 잰다.
enum EchoState : uint8_t { ECHO_IDLE, WAIT_RISE, WAIT_FALL, ECHO_READY };
volatile EchoState echoState = ECHO_IDLE;
volatile uint32_t triggerAt = 0;
volatile uint16_t echoUs = 0;

ISR(PCINT1_vect) {
  static uint32_t riseAt;
  const uint32_t now = micros();
  if (PINC & _BV(PC1)) {
    if (echoState != WAIT_RISE) return;
    riseAt = now;
    echoState = WAIT_FALL;
  } else if (echoState == WAIT_FALL) {
    echoUs = now - triggerAt <= echoTimeoutUs ? now - riseAt : 0;
    echoState = ECHO_READY;
  }
}

void scanDistance() {
  const uint32_t now = micros();
  if (echoState == ECHO_IDLE) {
    if (now - triggerAt < sonarPeriodUs) return;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      triggerAt = now;
      PORTC |= _BV(PC0);  // A0 TRIG
      delayMicroseconds(12);  // 인라인 최적화 후에도 10 µs 이상 유지한다.
      PORTC &= ~_BV(PC0);
      echoUs = 0;
      echoState = (PINC & _BV(PC1)) ? ECHO_READY : WAIT_RISE;
    }
    return;
  }
  if (echoState != ECHO_READY && now - triggerAt < echoTimeoutUs) return;
  uint16_t width;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    width = echoUs;
    echoState = ECHO_IDLE;
  }
  // 왕복 58 µs를 1 cm로 환산한다. 무응답과 범위 밖은 #00이다.
  uint8_t cm = (width + 29) / 58;
  if (cm < 2 || cm > 50) cm = 0;
  Serial.write('#');
  Serial.write('0' + cm / 10);
  Serial.write('0' + cm % 10);
}

// D2는 키패드 4열과 DIN이 공유한다. 모든 행이 입력일 때만 전송한다.
void writeRegister(uint8_t address, uint8_t value) {
  pinMode(din, OUTPUT);
  digitalWrite(cs, LOW);
  shiftOut(din, clk, MSBFIRST, address);
  shiftOut(din, clk, MSBFIRST, value);
  digitalWrite(cs, HIGH);
  pinMode(din, INPUT_PULLUP);
}

void addBlock(uint8_t *image, int8_t key) {
  uint8_t row = key / 4, col = key % 4;
  if (second != NONE) {
    if (first / 4 == 3) row = 3 - row;
    if (first % 4 == 3) col = 3 - col;
    if (first / 4 != second / 4) {
      const uint8_t tmp = row;
      row = col;
      col = tmp;
    }
  }
  image[row] |= 0xC0 >> (2 * col);
}

void refreshDisplay() {
  static uint8_t previous[4] = {};
  uint8_t image[4] = {};
  if (second == NONE) {
    addBlock(image, first == NONE ? 0 : 3);
  } else {
    if (litPad != NONE) addBlock(image, litPad);
    addBlock(image, 12 + beat);
  }
  for (uint8_t row = 0; row < 4; ++row) {
    if (image[row] == previous[row]) continue;
    writeRegister(2 * row + 1, image[row]);
    writeRegister(2 * row + 2, image[row]);
    previous[row] = image[row];
  }
}

int8_t readKey() {
  int8_t key = NONE;
  for (uint8_t row = 0; row < 4; ++row) {
    digitalWrite(rows[row], LOW);
    pinMode(rows[row], OUTPUT);
    delayMicroseconds(10);
    for (uint8_t col = 0; col < 4; ++col) {
      if (digitalRead(cols[col]) == LOW) {
        key = key == NONE ? 4 * row + col : MULTIPLE;
      }
    }
    pinMode(rows[row], INPUT_PULLUP);
  }
  return key;
}

void onPress(int8_t key, uint32_t now) {
  if (second == NONE) {
    if (key != 0 && key != 3 && key != 12 && key != 15) return;
    if (first == NONE) first = key;
    else if (first != key && (first / 4 == key / 4 || first % 4 == key % 4)) {
      second = key;
      held = MULTIPLE;
    }
    return;
  }
  if (key < PLAY) {
    sendCommand('A' + key);
    litPad = key;
    litAt = now;
    if (playing) started = true;
  } else if (key == PLAY) {
    playing = !playing;
    sendCommand(playing ? 'S' : 'P');
  } else if (key == ROLL) {
    sendCommand('R');
    lastRoll = now;
  } else if (key == UNDO) {
    sendCommand('U');
  } else {
    cleared = false;
  }
}

void scanKeys(uint32_t now) {
  static int8_t raw = NONE;
  static uint32_t changedAt = 0;
  const int8_t key = readKey();
  if (key != raw) {
    raw = key;
    changedAt = now;
  }
  if (now - changedAt < 15) return;
  // 동시에 누르거나 부팅 때 PLAY를 누른 경우 모두 놓을 때까지 기다린다.
  if (held == MULTIPLE && key != NONE) return;
  if (key != held) {
    if (second != NONE && held == ROLL) sendCommand('r');
    held = key;
    pressedAt = changedAt;
    if (key >= 0) onPress(key, now);
  }
  if (second == NONE) return;
  if (held == ROLL && now - lastRoll >= 100) {
    sendCommand('R');
    lastRoll = now;
  }
  if (held == CLEAR && !cleared && now - pressedAt >= 2000) {
    sendCommand('X');
    cleared = true;
    started = false;
    beat = 0;
    litPad = NONE;
  }
}

void setup() {
  Turntable::begin();
  Serial.begin(9600);
  heartbeat(millis());
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT_PULLUP);  // 센서를 뽑아도 ECHO가 떠 있지 않게 한다.
  PCMSK1 |= _BV(PCINT9);
  PCICR |= _BV(PCIE1);
  for (uint8_t pin : rows) pinMode(pin, INPUT_PULLUP);
  for (uint8_t pin : cols) pinMode(pin, INPUT_PULLUP);
  digitalWrite(clk, LOW);
  pinMode(clk, OUTPUT);
  digitalWrite(cs, HIGH);
  pinMode(cs, OUTPUT);
  writeRegister(0x0F, 0);
  writeRegister(0x0C, 0);
  writeRegister(0x09, 0);
  writeRegister(0x0B, 7);
  writeRegister(0x0A, 0);
  for (uint8_t i = 1; i <= 8; ++i) writeRegister(i, 0);
  if (readKey() == PLAY) {
    first = second = NONE;
    held = MULTIPLE;
  }
  refreshDisplay();
  writeRegister(0x0C, 1);
}

void loop() {
  const uint32_t now = millis();
  scanKeys(now);
  if (now - lastPing >= 1000) heartbeat(now);
  scanDistance();
  scanPlatter();
  if (litPad != held && now - litAt >= 80) litPad = NONE;
  refreshDisplay();
}
