#include <Wire.h>

// UNO A4/A5 → AS5600 SDA/SCL. 모터는 구동하지 않는다.
constexpr uint8_t sensor = 0x36;

int readAngle() {
  Wire.beginTransmission(sensor);
  Wire.write(0x0B);
  if (Wire.endTransmission(false) || Wire.requestFrom(sensor, uint8_t(3)) != 3) return -1;
  const uint8_t status = Wire.read();
  const int upper = Wire.read() & 15;
  const int angle = (upper << 8) | Wire.read();
  return (status & 0x38) == 0x20 ? angle : -2;
}

void setup() {
  for (uint8_t pin = 10; pin <= 13; ++pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(5000, true);
}

void loop() {
  static int previous = -99;
  static bool active = false;
  static int sign = 0;
  static long travel = 0;
  static long displayed = 0;
  static uint32_t lastPrint = 0;
  delay(5);
  const int angle = readAngle();
  const int command = Serial.read();
  if (angle < 0) {
    if (previous != angle || command == '0') {
      Serial.println(angle == -1 ? F("센서 배선을 확인하세요.") : F("자석 위치와 간격을 확인하세요."));
    }
    previous = angle;
    active = false;
    return;
  }
  if (previous < 0) Serial.println(F("CD 표시를 12시에 맞추고 0을 보내세요."));

  if (command == '0') {
    active = true;
    sign = 0;
    travel = displayed = 0;
    previous = angle;
    Serial.println(F("0.00초 / 먼저 시계 방향으로 3시까지 돌리세요."));
  }
  int delta = angle - previous;
  previous = angle;
  if (!active) return;
  if (delta > 2048) delta -= 4096;
  if (delta < -2048) delta += 4096;
  travel += delta;

  // 첫 11.25도는 방향 확인에 쓴다. TurntableCheck에서 1은 감소, 2는 증가였다.
  if (!sign) {
    if (abs(travel) < 128) return;
    sign = travel < 0 ? -1 : 1;
    Serial.println(sign < 0 ? F("시계 방향 명령 1") : F("시계 방향 명령 2"));
  }

  // 한 바퀴는 4096카운트, 루프는 8초. 정지 중 작은 흔들림은 출력만 생략한다.
  if (millis() - lastPrint < 80 || abs(travel - displayed) < 4) return;
  lastPrint = millis();
  displayed = travel;
  Serial.print(sign * travel / 512.0, 2);
  Serial.println(F("초"));
}
