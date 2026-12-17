// DAC의 오디오 선을 분리하고 PAM8403과 스피커만 점검한다.
// XIAO D2 → 10 kΩ → 앰프 입력 L. 입력 L과 입력 G 사이에 220 Ω.
// XIAO GND와 앰프 입력 G, 전원 GND를 연결한다.

void setup() {
  pinMode(D2, OUTPUT);
  digitalWrite(D2, LOW);
  delay(1000);
}

void loop() {
  tone(D2, 660, 600);
  delay(2000);
}
