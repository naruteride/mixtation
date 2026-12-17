// UNO D1(TX) → 분압기 → XIAO D7(RX). 양쪽 GND를 연결한다.
// 매초 ! 전송. 위 세 줄은 @A~@L 전송. PLAY를 누르면 표시 방향을 맞춘다.
constexpr uint8_t rows[] = {9, 8, 7, 6};
constexpr uint8_t cols[] = {5, 4, 3, 2};
constexpr uint8_t din = cols[3], clk = A2, cs = A3;
int first = 0, second = 3;
bool padLit = false;
uint32_t litAt = 0;

// D2는 키패드 4열과 DIN이 공유한다. 모든 행이 입력일 때만 전송한다.
void writeRegister(uint8_t address, uint8_t value) {
  pinMode(din, OUTPUT);
  digitalWrite(cs, LOW);
  shiftOut(din, clk, MSBFIRST, address);
  shiftOut(din, clk, MSBFIRST, value);
  digitalWrite(cs, HIGH);
  pinMode(din, INPUT_PULLUP);
}

void showBlock(uint8_t row, uint8_t col) {
  const uint8_t mask = 0xC0 >> (2 * col);
  for (uint8_t i = 0; i < 8; ++i) {
    writeRegister(i + 1, i / 2 == row ? mask : 0);
  }
}

void clearMatrix() {
  for (uint8_t i = 1; i <= 8; ++i) writeRegister(i, 0);
  padLit = false;
}

int readKey() {
  int key = -1;
  for (uint8_t row = 0; row < 4; ++row) {
    digitalWrite(rows[row], LOW);
    pinMode(rows[row], OUTPUT);
    delayMicroseconds(10);
    for (uint8_t col = 0; col < 4; ++col) {
      if (digitalRead(cols[col]) == LOW) {
        key = key == -1 ? 4 * row + col : -2;
      }
    }
    pinMode(rows[row], INPUT_PULLUP);
  }
  return key;
}

void onPress(int key) {
  int row = key / 4, col = key % 4;
  if (second == -1) {
    // 불이 켜진 모서리와 같은 위치의 키를 두 번에 걸쳐 선택한다.
    if ((row != 0 && row != 3) || (col != 0 && col != 3)) return;
    if (first == -1) {
      first = key;
      showBlock(0, 3);
    } else if (first != key && (first / 4 == row || first % 4 == col)) {
      second = key;
      clearMatrix();
    }
    return;
  }
  if (key == 12) {
    first = second = -1;
    padLit = false;
    showBlock(0, 0);
    return;
  }
  if (key >= 12) return;

  Serial.write('@');
  Serial.write(uint8_t('A' + key));
  if (first / 4 == 3) row = 3 - row;
  if (first % 4 == 3) col = 3 - col;
  if (first / 4 == second / 4) showBlock(row, col);
  else showBlock(col, row);
  padLit = true;
  litAt = millis();
}

void setup() {
  Serial.begin(9600);
  Serial.write('!');
  for (uint8_t pin = 10; pin <= 13; ++pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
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
  clearMatrix();
  writeRegister(0x0C, 1);
}

void loop() {
  static uint32_t lastPing = 0;
  if (millis() - lastPing >= 1000) {
    lastPing = millis();
    Serial.write('!');
  }

  static int last = -1;
  static uint32_t changed = 0;
  static bool held = false;
  const int key = readKey();
  if (key != last) {
    last = key;
    changed = millis();
  }
  if (millis() - changed < 15) return;
  if (key == -1) {
    held = false;
    if (padLit && millis() - litAt >= 80) clearMatrix();
  } else if (!held) {
    held = true;
    if (key >= 0) onPress(key);
  }
}
