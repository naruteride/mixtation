// UNO D1(TX) → 분압기 → XIAO D7(RX). 두 보드의 GND를 연결한다.
constexpr uint8_t rows[] = {9, 8, 7, 6};
constexpr uint8_t cols[] = {5, 4, 3, 2};
constexpr uint8_t din = cols[3], clk = A2, cs = A3;
constexpr int8_t NONE = -1, MULTIPLE = -2;
constexpr int8_t PLAY = 12, ROLL = 13, UNDO = 14, CLEAR = 15;
constexpr uint16_t beatMs = 500;

int8_t first = 0, second = 3;  // 매트릭스 양쪽 위 모서리에 대응하는 키
int8_t held = NONE, litPad = NONE;
bool playing = true, started = false, cleared = false;
uint32_t beatAt = 0, pressedAt = 0, litAt = 0, lastRoll = 0, lastPing = 0;
uint8_t beat = 0;

void sendCommand(char command) {
  Serial.write('@');
  Serial.write(command);
}

void heartbeat(uint32_t now) {
  Serial.write('!');
  sendCommand(playing ? 'S' : 'P');
  lastPing = now;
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
    if (playing && !started) {
      started = true;
      beatAt = now;
    }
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
  for (uint8_t pin = 10; pin <= 13; ++pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(9600);
  heartbeat(millis());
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
  static uint32_t previous = 0;
  const uint32_t now = millis();
  if (!playing) beatAt += now - previous;
  previous = now;
  if (playing && started && now - beatAt >= beatMs) {
    beatAt += beatMs;
    beat = (beat + 1) % 4;
  }
  scanKeys(now);
  if (now - lastPing >= 1000) heartbeat(now);
  if (litPad != held && now - litAt >= 80) litPad = NONE;
  refreshDisplay();
}
