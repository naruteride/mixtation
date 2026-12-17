#include <Wire.h>

// Arduino UNO, 5 V 대응 모듈. SDA → A4, SCL → A5
constexpr uint8_t sensor = 0x36;
constexpr uint8_t statusRegister = 0x0B;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(5000, true);
}

void loop() {
  delay(100);
  // STATUS, RAW ANGLE 상위 바이트, 하위 바이트를 순서대로 읽음.
  Wire.beginTransmission(sensor);
  Wire.write(statusRegister);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(sensor, uint8_t(3)) != 3) {
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println(F("센서 연결 실패."));
    return;
  }

  const uint8_t status = Wire.read();
  const uint16_t high = Wire.read() & 0x0F;
  const uint16_t angle = (high << 8) | Wire.read();
  const bool valid = (status & 0x38) == 0x20;
  digitalWrite(LED_BUILTIN, valid ? HIGH : LOW);

  if (status & 0x08) {
    Serial.println(F("자석을 조금 멀리 옮기시오."));
  } else if (!(status & 0x20)) {
  } else if (status & 0x10) {
    Serial.println(F("자석을 조금 가까이 옮기시오."));
  } else {
    Serial.print(F("정상  각도 "));
    Serial.print(angle * (360.0 / 4096.0), 1);
    Serial.println(F("도"));
  }
}
