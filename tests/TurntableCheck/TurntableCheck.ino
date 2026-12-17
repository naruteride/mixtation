#include <Wire.h>

// UNO A4/A5 → AS5600 SDA/SCL, D10~D13 → ULN2003 IN1~IN4
constexpr uint8_t sensor = 0x36;
constexpr uint8_t phases[] = {1, 3, 2, 6, 4, 12, 8, 9};

void setCoils(uint8_t mask) {
  for (uint8_t i = 0; i < 4; ++i) digitalWrite(10 + i, (mask >> i) & 1);
}

int readAngle() {
  Wire.beginTransmission(sensor);
  Wire.write(0x0B);  // STATUS 다음에 RAW ANGLE 두 바이트가 이어짐
  if (Wire.endTransmission(false) || Wire.requestFrom(sensor, uint8_t(3)) != 3) return -1;
  const uint8_t status = Wire.read();
  const int upper = Wire.read() & 15;
  const int angle = (upper << 8) | Wire.read();
  if (status & 0x08) return -2;
  if (!(status & 0x20) || (status & 0x10)) return -3;
  return angle;
}

void showStatus(int angle) {
  if (angle == -1) Serial.println(F("센서 연결 확인. A4, A5, 전원"));
  else if (angle == -2) Serial.println(F("자석을 조금 멀리 옮기시오."));
  else if (angle == -3) Serial.println(F("자석을 칩 중앙에 맞추고 조금 가까이 옮기시오."));
  else Serial.println(F("준비 완료. 1 또는 2로 회전, 0으로 정지"));
}

void measureTurn(bool reverse) {
  const int initial = readAngle();
  if (initial < 0) {
    showStatus(initial);
    return;
  }

  int previous = initial;
  long travel = 0;
  uint8_t phase = 0;
  uint32_t start = micros();
  uint32_t baseline = start;
  // 초당 512 하프스텝. 처음 0.25초는 기어 유격을 넘긴 후 기준점을 잡는 구간
  for (uint16_t step = 0; step < 5120; ++step) {
    const uint32_t due = step * 15625UL / 8;
    while (uint32_t(micros() - start) < due) {}
    if (Serial.read() == '0') {
      setCoils(0);
      Serial.println(F("정지"));
      return;
    }
    setCoils(phases[phase]);
    phase = (phase + (reverse ? 7 : 1)) & 7;
    if (step % 4) continue;

    const int angle = readAngle();
    if (angle < 0) {
      setCoils(0);
      showStatus(angle);
      return;
    }
    if (step <= 128) {
      baseline = micros();
      previous = angle;
      continue;
    }
    int delta = angle - previous;
    if (delta > 2048) delta -= 4096;
    if (delta < -2048) delta += 4096;
    previous = angle;
    travel += delta;
    if (abs(travel) >= 4096) {
      const uint32_t elapsed = micros() - baseline;
      setCoils(0);
      Serial.print(F("한 바퀴 "));
      Serial.print(elapsed / 1000000.0, 2);
      Serial.println(travel > 0 ? F("초 / 각도 증가") : F("초 / 각도 감소"));
      return;
    }
  }
  setCoils(0);
  Serial.println(F("10초 동안 한 바퀴를 감지하지 못했습니다. 축과 자석 고정을 확인하십시오용."));
}

void setup() {
  for (uint8_t pin = 10; pin <= 13; ++pin) pinMode(pin, OUTPUT);
  setCoils(0);
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(5000, true);
}

void loop() {
  static int lastStatus = -99;
  const int angle = readAngle();
  const int status = angle < 0 ? angle : 0;
  if (status != lastStatus) showStatus(angle);
  lastStatus = status;
  const int command = Serial.read();
  if (command == '1' || command == '2') {
    measureTurn(command == '2');
    while (Serial.available()) Serial.read();
  }
  delay(100);
}
