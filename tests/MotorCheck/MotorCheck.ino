// Arduino UNO D10~D13 → ULN2003 IN1~IN4. 모터 전원은 외부 5 V.
constexpr uint8_t pins[] = {10, 11, 12, 13};
constexpr uint8_t phases[] = {1, 3, 2, 6, 4, 12, 8, 9};  // 최하위 비트가 IN1
constexpr uint16_t stepsPerSecond = 512;

void setCoils(uint8_t mask) {
  for (uint8_t i = 0; i < 4; ++i) {
    digitalWrite(pins[i], (mask >> i) & 1);
  }
}

void testTurn(bool reverse) {
  Serial.println(F("8초 회전 시작"));
  uint8_t phase = 0;
  const uint32_t start = micros();
  for (uint16_t step = 1; step <= 8 * stepsPerSecond; ++step) {
    setCoils(phases[phase]);
    phase = (phase + (reverse ? 7 : 1)) & 7;
    const uint32_t deadline = step * 1000000UL / stepsPerSecond;
    while (uint32_t(micros() - start) < deadline) {}
  }
  setCoils(0);
  while (Serial.available()) Serial.read();
  Serial.println(F("정지. 다시 돌리려면 1, 반대 방향은 2"));
}

void setup() {
  for (uint8_t pin : pins) pinMode(pin, OUTPUT);
  setCoils(0);
  Serial.begin(115200);
  Serial.println(F("모터 대기 중. 1을 보내면 약 한 바퀴, 2는 반대 방향"));
}

void loop() {
  const int command = Serial.read();
  if (command == '1' || command == '2') testTurn(command == '2');
}
