// 4×4 키패드의 8개 선을 UNO D2~D9에 한 가닥씩 연결한다.
constexpr uint8_t firstPin = 2;
const char *const names[] = {
  "킥", "스네어", "하이햇", "베이스",
  "에어혼", "덥 사이렌", "레이저", "코드 스탭",
  "라이저", "서브 드롭", "리버스 심벌", "카우벨",
  "PLAY", "ROLL", "UNDO", "CLEAR"
};
uint8_t keys[16];
uint8_t count = 0;

// 한 선만 LOW로 내리고, 키를 통해 그 선과 연결된 다른 선을 찾는다.
uint8_t readPair() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 7; ++i) {
    digitalWrite(firstPin + i, LOW);
    pinMode(firstPin + i, OUTPUT);
    delayMicroseconds(10);
    for (uint8_t j = i + 1; j < 8; ++j) {
      if (digitalRead(firstPin + j) == LOW) mask |= bit(i) | bit(j);
    }
    pinMode(firstPin + i, INPUT_PULLUP);
  }
  return mask;
}

void printPins(const uint8_t *masks) {
  for (uint8_t i = 0; i < 4; ++i) {
    for (uint8_t j = 0; j < 8; ++j) {
      if (masks[i] == bit(j)) {
        Serial.print(F(" D"));
        Serial.print(firstPin + j);
      }
    }
  }
  Serial.println();
}

bool checkLayout() {
  uint8_t rows[4], cols[4];
  for (uint8_t i = 0; i < 4; ++i) {
    rows[i] = keys[4*i] & keys[4*i+1];
    cols[i] = keys[i] & keys[i+4];
  }
  for (uint8_t i = 0; i < 16; ++i) {
    if (keys[i] != (rows[i / 4] | cols[i % 4])) return false;
  }
  Serial.println(F("16개 정상"));
  Serial.print(F("행"));
  printPins(rows);
  Serial.print(F("열"));
  printPins(cols);
  return true;
}

void onPress(uint8_t pair) {
  for (uint8_t i = 0; i < count; ++i) {
    if (keys[i] != pair) continue;
    if (count == 16) Serial.println(names[i]);
    else Serial.println(F("이미 누른 키입니다. 다음 키를 누르세요."));
    return;
  }
  if (count == 16) return;
  keys[count++] = pair;
  Serial.print(count);
  Serial.println(F("/16"));
  if (count == 16 && !checkLayout()) {
    count = 0;
    Serial.println(F("순서가 맞지 않습니다. 왼쪽 위부터 다시 누르세요."));
  }
}

void setup() {
  for (uint8_t pin = 2; pin <= 9; ++pin) pinMode(pin, INPUT_PULLUP);
  for (uint8_t pin = 10; pin <= 13; ++pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(115200);
  Serial.println(F("왼쪽 위부터 오른쪽으로 한 줄씩, 16개를 차례로 누르세요."));
}

void loop() {
  static uint8_t last = 0;
  static uint32_t changed = 0;
  static bool held = false;
  const uint8_t pair = readPair();
  if (pair != last) {
    last = pair;
    changed = millis();
  }
  if (millis() - changed < 15) return;
  if (!pair) held = false;
  else if (!held) {
    held = true;
    const uint8_t rest = pair & (pair - 1);
    if (rest && !(rest & (rest - 1))) onPress(pair);
    else Serial.println(F("한 번에 한 키씩 누르세요."));
  }
}
