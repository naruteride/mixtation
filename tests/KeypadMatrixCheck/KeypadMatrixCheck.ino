// UNO + 4×4 키패드 + MAX7219 모듈 1개. D2는 4열과 DIN이 공유한다.
constexpr uint8_t rows[] = {9, 8, 7, 6};
constexpr uint8_t cols[] = {5, 4, 3, 2};
constexpr uint8_t din = cols[3], clk = A2, cs = A3;
const char *const names[] = {
  "킥", "스네어", "하이햇", "베이스",
  "에어혼", "덥 사이렌", "레이저", "코드 스탭",
  "라이저", "서브 드롭", "리버스 심벌", "카우벨",
  "PLAY", "ROLL", "UNDO", "CLEAR"
};

// 모든 행이 입력일 때만 호출한다.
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
  static int first = -1, second = -1;
  int row = key / 4, col = key % 4;
  if (second == -1) {
    if ((row != 0 && row != 3) || (col != 0 && col != 3)) {
      Serial.println(F("불이 켜진 모서리의 키를 누르시오."));
      return;
    }
    if (first == -1) {
      first = key;
      showBlock(0, 3);
      Serial.println(F("두 번째 모서리의 키를 누르시오."));
      return;
    }
    if (first == key || (first / 4 != row && first % 4 != col)) {
      Serial.println(F("첫 번째 모서리와 이웃한 모서리를 고르시오."));
      return;
    }
    second = key;
    Serial.print(F("방향 설정 완료. 모서리 "));
    Serial.print(first + 1);
    Serial.print(F(", "));
    Serial.println(second + 1);
    Serial.println(F("아무 키나 하나씩 누르시오."));
    return;
  }

  // 두 기준점으로 모듈의 회전과 좌우 반전을 보정한다.
  if (first / 4 == 3) row = 3 - row;
  if (first % 4 == 3) col = 3 - col;
  if (first / 4 == second / 4) showBlock(row, col);
  else showBlock(col, row);
  Serial.println(names[key]);
}

void setup() {
  Serial.begin(115200);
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
  writeRegister(0x0F, 0);  // 전체 점등 해제
  writeRegister(0x0C, 0);  // 초기화 중 표시 끄기
  writeRegister(0x09, 0);  // 디코딩 해제
  writeRegister(0x0B, 7);  // 8줄 사용
  writeRegister(0x0A, 0);  // 최소 밝기
  showBlock(0, 0);
  writeRegister(0x0C, 1);
  Serial.println(F("매트릭스에서 불이 켜진 모서리와 같은 위치의 키를 누르시오."));
}

void loop() {
  static int last = -1;
  static uint32_t changed = 0;
  static bool held = false;
  const int key = readKey();
  if (key != last) {
    last = key;
    changed = millis();
  }
  if (millis() - changed < 15) return;
  if (key == -1) held = false;
  else if (!held) {
    held = true;
    if (key >= 0) onPress(key);
  }
}
