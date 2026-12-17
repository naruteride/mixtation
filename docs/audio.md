# Mixtation 부품과 배선

[연주 방법](../README.md) | [전원](#전원) | [핀 배치](#핀-배치) | [오디오](#오디오) | [턴테이블](#턴테이블)

## 추가 구매

**수령 마감은 12월 16일(수)**이다. 결제 화면에서 서울 구로구 도착 예정일이 16일 이내인 국내 발송 상품만 주문한다.

**예상 합계 60,260원** = 상품 39,660원 + 배송비 20,600원

12월 14일 쿠팡 상품 페이지 기준이다. 배송비가 ‘묶음’인 상품은 바로 위 상품과 함께 계산했다.

| 용도 | 쿠팡 상품과 옵션 | 상품가(원) | 배송비(원) | 도착 예정 |
| --- | --- | ---: | ---: | --- |
| 회전 센서 | [하이제니스 AS5600 42 mm, 자석 포함](https://www.coupang.com/vp/products/9389822438?itemId=27883320011&vendorItemId=94842359441) | 11,000 | 무료 | 12/15(화) |
| 5 V 전원 | [iWhere IAC-120A 5 V 2.4 A 2포트](https://www.coupang.com/vp/products/7802711600?itemId=21136576116&vendorItemId=88198241815) | 3,800 | 3,000 | 12/15(화) |
| DAC | [하이제니스 PCM5102A](https://www.coupang.com/vp/products/7206616240?itemId=18226763301&vendorItemId=85374301215) | 9,090 | 무료 | 12/16(수) |
| VOL 내장 앰프 | [싸이피아 CC7 PAM8403](https://www.coupang.com/vp/products/207530816?itemId=614512284&vendorItemId=4612413592) | 2,100 | 2,900 | 12/16(수) |
| 모터 축 고정 | [CLH GT2 20T 내경 5 mm](https://www.coupang.com/vp/products/8551337371?itemId=602249295&vendorItemId=4578044516) | 1,690 | 묶음 | 12/16(수) |
| 스피커 | [스마트포커스 4 Ω 3 W 40 mm](https://www.coupang.com/vp/products/9242277381?itemId=27330022663&vendorItemId=94296363878) | 1,100 | 3,000 | 12/16(수) |
| 8×8 조명 | [스마트포커스 MAX7219 파랑 모듈](https://www.coupang.com/vp/products/9242277376?itemId=27330022620&vendorItemId=94296363869) | 1,980 | 묶음 | 12/16(수) |
| 5 V 분기선 | [민화 U101 USB-A 수 22 AWG 1 m](https://www.coupang.com/vp/products/7173315711?itemId=18076850167&vendorItemId=85229904698) | 700 | 3,000 | 12/16(수) |
| 아크릴 받침판 | [ATIGO 지름 100 mm, 두께 2 mm, 무타공 10장](https://www.coupang.com/vp/products/9498860714?itemId=28296954628&vendorItemId=92200758398) | 6,700 | 3,000 | 12/16(수) |
| 슬립매트 | [비접착 펠트지 흰색 1 mm 1장](https://www.coupang.com/vp/products/34381955?itemId=128304277&vendorItemId=4586353105) | 800 | 3,000 | 12/16(수) |
| 전원 안정화 | [부품세상 470 µF 16 V 5개입](https://www.coupang.com/vp/products/1062907775?itemId=2008198065&vendorItemId=70008057172) | 700 | 2,700 | 12/16(수) |

## 보유 부품

- UNO와 USB-B 케이블, XIAO ESP32-C5와 USB-C 전원, 브레드보드, 점퍼선
- 4×4 키패드, 가변저항 1개, 초음파 센서, 3핀 수동 부저, 택트 스위치 3개
- 조명용 적색, 녹색, 노란색, 청색 LED 각 1개, DRIVE용 적색 LED 2개
- 220 Ω 10개(조명 4개, 부저 1개, DRIVE 5개), 10 kΩ 5개(분압기 4개, 앰프 입력 1개)
- 28BYJ-48 5 V 스테퍼 모터, ULN2003 드라이버, CD, 300 × 200 × 12 mm MDF판

## 전원

| 전원 | 연결 |
| --- | --- |
| 기존 USB-C 전원 | XIAO. 보드의 5 V 핀은 비워 둔다 |
| 새 충전기 1번 포트 | USB-B 케이블로 UNO에 연결 |
| UNO 5 V | AS5600, 초음파 센서, PCM5102A VIN |
| 새 충전기 2번 포트 | U101의 5 V와 GND를 ULN2003, PAM8403, MAX7219에 각각 분기 |

모든 GND는 공통으로 묶고 각 전원의 5 V 선은 분리한다. 모터와 앰프 전원선은 U101을 짧게 잘라 납땜한다. ULN2003과 PAM8403의 전원 단자에 각각 470 µF를 하나씩 단다. +극은 5 V, −극은 GND에 연결한다.

## 핀 배치

| 보드 | 핀 | 연결 |
| --- | --- | --- |
| [UNO](https://docs.arduino.cc/hardware/uno-rev3/) | D1 (TX) | 분압기를 거쳐 XIAO D7 (RX) |
| UNO | D9, D8, D7, D6 | 키패드 위에서부터 1~4행 |
| UNO | D5, D4, D3, D2 | 키패드 왼쪽부터 1~4열 |
| UNO | D10–D13 | ULN2003 IN1–IN4 순서. 모터 5핀 플러그는 드라이버에 연결 |
| UNO | A0, A1 | [HC-SR04](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts) 형식 초음파 센서의 TRIG, ECHO |
| UNO | D2, A2, A3 | MAX7219의 DIN, CLK, CS 순서. D2는 키패드 4열과 공유 |
| UNO | A4, A5 | 5 V 대응 AS5600의 SDA, SCL. 주소 `0x36`, `Wire.begin()` 직후 `Wire.setClock(400000)` 설정 |
| [XIAO](https://wiki.seeedstudio.com/xiao_esp32c5_getting_started/) | D0 | ECHO 가변저항 가운데 단자. 시계 방향 끝은 3.3 V, 반대쪽은 GND |
| XIAO | D1, D4, D5, D6 | 적색, 녹색, 노란색, 청색 LED 순서. 각각 220 Ω을 거쳐 양극에 연결하고 음극은 GND |
| XIAO | D2 | 220 Ω을 거쳐 수동 부저의 S 또는 SIG |
| XIAO | D8, D9, D10 | PCM5102A의 BCK, LCK, DIN 순서 |

UNO는 키 입력, CD 각도, 손과 센서 사이의 거리를 XIAO에 보낸다. UART는 115200 bps로 설정하고 XIAO D7은 수신 전용으로 쓴다. **XIAO에 5 V를 직접 넣지 않는다.** UNO D1 신호는 10 kΩ 4개로 약 3 V까지 낮춘다.

```text
UNO D1 ── 10 kΩ ──┬── XIAO D7
                  └── 10 kΩ ──┬── 10 kΩ ── GND
                              └── 10 kΩ ── GND
```

### 키패드와 8×8 조명

브레드보드에서 UNO D2, 키패드 4열, MAX7219의 DIN을 같은 줄에 꽂는다. 동봉된 파란색 매트릭스를 최저 밝기로 켠다. 재생 시작 각도를 기준으로 CD가 22.5°씩 돌 때마다 아래 줄을 한 칸씩 옮긴다.

1. 키를 읽을 때 CLK는 LOW, CS는 HIGH로 둔다. 한 행씩 LOW로 내리고 다른 행과 열은 내부 풀업 입력으로 둔다. 한 번에 한 키만 누른다.
2. 표시를 바꿀 때 모든 행을 입력으로 돌린 뒤 D2만 출력으로 바꾼다. CS를 LOW로 내리고 [16비트를 전송한 뒤 HIGH로 올린다](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX7219-MAX7221.pdf#page=6). D2를 다시 내부 풀업 입력으로 돌린다.

## 오디오

```text
PCM5102A L ── 1.1 kΩ ──┬── 10 kΩ ──┬── PAM8403 L 입력
                       │           └── KILL 1 ── GND
                       └── DRIVE ──┬── LED 1 |>| ── GND
                                   └── LED 2 |<| ── GND

XIAO D2 ── 220 Ω ─────┬── 부저 S
                      └── KILL 2 ── GND
```

- **스피커**는 [PAM8403](https://www.diodes.com/part/view/PAM8403)의 L+와 L− 사이에 연결한다. 입력 G는 GND에 연결한다. **L−는 접지하지 않는다.** 볼륨은 최소에서 올린다.
- **DRIVE**는 220 Ω 5개를 직렬로 이어 [1.1 kΩ](https://www.ti.com/product/PCM5102A)을 만든다. 택트 스위치와 GND 사이에 적색 LED 2개를 서로 반대 방향으로 병렬 연결한다. [큰 신호에서만 음색이 거칠어지므로](https://synthmaker.com/circuits/clipping-diodes/) 킥을 반복하며 버튼을 눌러 확인한다.
- **부저**는 [3.3 V PWM](https://sensorkit.joy-it.net/en/sensors/ky-006)을 지원하고 S가 LOW일 때 소리가 꺼지는 모듈 기준이다. −는 GND, 3.3 V 대응 VCC는 XIAO 3.3 V에 연결한다. NC와 용도가 불분명한 핀은 비워 둔다. 레이저 재생 때 D2의 주파수를 0.1초 동안 2.5 kHz에서 1.5 kHz로 낮춘다.
- **KILL**은 택트 스위치 2개를 나란히 놓고 단단한 덮개 하나로 동시에 누른다. 한쪽은 앰프 입력, 다른 쪽은 부저 신호를 접지한다. 두 신호선은 서로 연결하지 않는다. 조립 후 KILL을 누른 채 레이저 키를 눌러 두 출력이 모두 조용한지 확인한다.

### 재생 설정

- Arduino IDE에서 `XIAO_ESP32C5`를 선택하고 PSRAM과 USB CDC On Boot를 켠다. 두 보드 모두 USB 시리얼 연결을 기다리지 않고 시작한다.
- 플래시에 저장한 22,050 Hz 모노 WAV를 선형 보간해 44,100 Hz, 16비트 I²S로 출력한다. 8초 루프와 에코 버퍼는 PSRAM에 둔다. 손이 가까워지면 저역 통과 필터의 차단 주파수를 낮춘다.
- [PCM5102A](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf#page=25)의 SCK는 GND에 연결한다. 뒷면 점퍼는 FMT, DEMP, FLT를 LOW, XSMT를 HIGH(3.3 V)로 설정한다.

## 턴테이블

MDF 왼쪽에 CD, 오른쪽에 키패드와 노브를 둔다. KILL과 DRIVE는 앞쪽, 초음파 센서는 뒤쪽 모서리에 위를 향해 단다.

1. 28BYJ-48의 축이 위를 향하도록 모터를 글루건으로 MDF에 고정한다. 축 지름이 5 mm인지 확인하고 풀리의 고정나사를 축의 평평한 면에 맞춰 육각렌치로 조인다.
2. **지름 100 mm 무타공 아크릴 원판 1장**의 중심을 풀리 윗면에 맞춰 수평으로 붙인다. 1 mm 펠트를 원판 크기로 잘라 가운데를 뚫고 원판에만 붙인다.
3. 지름 14.5 mm의 플라스틱 조각을 중심에 붙여 가이드로 쓴다. 펠트보다 높고 CD 윗면보다 낮게 맞춘다. **CD는 접착하지 않는다.**
4. CD 구멍 위에 얇은 플라스틱 조각을 붙이고 그 중심에 자석을 임시 고정한다. 단단한 포장재를 접어 MDF에 고정하고 AS5600 칩이 자석을 내려다보게 단다. [초기 간격은 1.5 mm](https://look.ams-osram.com/m/4f8342513a447495/original/AS5600_UG000254_2-00.pdf#page=6)로 맞춘다.

### 보정

- AS5600은 [한 지름의 양 끝이 N극과 S극인 자석](https://look.ams-osram.com/m/3ac60b27c91075b5/original/AS5600-FS000133-2-00.pdf#page=3)이 필요하다. 동봉 자석의 극 방향은 상품 설명에 없다. CD를 한 바퀴 돌려 [RAW ANGLE](https://look.ams-osram.com/m/dea9085545cea895/original/AS5600_AB-POT_UG000378_1-00.pdf#page=9)(`0x0C`, `0x0D`)이 0–4095를 한 번 훑는지 확인한 뒤 자석을 고정한다.
- 모터는 [하프스텝](https://docs.circuit.rocks/motors/28byj-48/)으로 초당 512스텝에서 시작해 받침판 10회전에 80초가 걸리도록 조정한다. 초음파 응답을 기다리는 동안에도 모터를 계속 구동한다.
- 각도 경계에서 4095 → 0은 +1, 0 → 4095는 −1로 계산하고 시계 방향을 양수로 맞춘다. 스크래치 중에는 `각도 변화량 × 8초 / 4096`만큼 루프 안에서 재생 위치를 옮긴다. CD가 7.5 RPM으로 돌아오면 그 위치부터 정상 재생한다.
