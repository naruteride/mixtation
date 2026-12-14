# XIAO ESP32-C5 배선

[조립](../README.md#조립) | [추가 구매](#추가-구매) | [전원](#전원) | [키패드와 모터](#키패드와-모터) | [AS5600](#as5600) | [조명](#도트-매트릭스) | [오디오](#오디오-회로)

## 핀 배치

Arduino IDE에서 `XIAO_ESP32C5`를 선택하고 PSRAM과 USB CDC On Boot를 켠다. 음원은 플래시, 루프와 에코 버퍼는 PSRAM에 둔다. 부팅 시 시리얼 연결을 기다리지 않는다.

| [XIAO](https://wiki.seeedstudio.com/xiao_esp32c5_getting_started/) | GPIO | 연결 |
| --- | --- | --- |
| D0 | 1 | ECHO 가운데 단자. 시계 방향 끝은 3.3 V, 반대쪽은 GND. D0과 GND 사이에 100 nF |
| D1 | 0 | 74AHCT125를 거쳐 MAX7219 LOAD |
| D2, D3 | 25, 7 | 부팅 설정용으로 비워 둠 |
| D4 | 23 | I²C SDA → AS5600 SDA, MCP23017 13번 |
| D5 | 24 | I²C SCL → AS5600 SCL, MCP23017 12번 |
| D6, D7 | 11, 12 | 74AHCT125를 거쳐 MAX7219 DIN, CLK |
| D8 | 8 | I²S BCLK → PCM5102A BCK |
| D9 | 9 | I²S WS → PCM5102A LRCK(LCK) |
| D10 | 10 | I²S 데이터 → PCM5102A DIN |

## 추가 구매

XIAO, 4×4 키패드, ECHO 가변저항, 28BYJ-48(DC 5 V), ULN2003, LED 4개, 1088BS, MDF판은 보유품을 쓴다. 아래 부품은 수량 표시가 없으면 각 1개다.

| 용도 | 부품 |
| --- | --- |
| 턴테이블 | 120 mm CD, 100~110 mm 아크릴 받침판, 펠트, 14.5 mm 중심 가이드, 플라스틱 캡, 28BYJ-48 양면 가공축용 허브 |
| 회전 감지 | [Grove AS5600](https://wiki.seeedstudio.com/Grove-12-bit-Magnetic-Rotary-Position-Sensor-AS5600/), 4핀 케이블, 직경 방향 착자 자석(지름 6 mm, 두께 2.5 mm), 고정대, 나사 |
| 입력과 조명 | [MCP23017-E/SP](https://www.microchip.com/en-us/product/MCP23017) DIP-28, [MAX7219CNG+](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX7219-MAX7221.pdf) DIP-24, [SN74AHCT125N](https://www.ti.com/lit/ds/symlink/sn74ahct125.pdf) DIP-14 |
| 오디오 | [PCM5102A 모듈](https://www.devicemart.co.kr/goods/view?no=15366652)(5 V VIN, 3.3 V 레귤레이터 내장), MCP6004-I/P DIP-14(U1), [MAX98306 모듈](https://www.adafruit.com/product/987) |
| 초음파 필터 | [URM09 아날로그형 SEN0307](https://wiki.dfrobot.com/sen0307/), [NSL-32SR3](https://www.advancedphotonix.com/wp-content/uploads/2022/03/DS-NSL-32SR3.pdf), 100 kΩ 트리머 |
| 조작부 | VOL 10 kΩ 로그형 가변저항, 순간식 SPDT 버튼 3개(선차단형), 유지형 토글 SPDT 1개와 SPST 2개 |
| 스피커 | [메인 4 Ω 3 W](https://www.adafruit.com/product/1314), [진동 스피커 DAEX19CT-4](https://daytonaudio.com/product/1174/daex19ct-4-coin-type-19mm-exciter-5w-4-ohm) 4 Ω 5 W, 얇은 진동판, 고무 받침 |
| 수동 피에조 | PKM22EPPH2001-B0(2 kHz), PKM13EPYH4000-A0(4 kHz) |
| 전원과 배선 | 정전압 5 V 3 A 어댑터, USB-A 출력 전원 분배 단자, USB-A → USB-C 케이블, 예비 출력 2핀 단자, 만능기판, 배선재 |
| 다이오드 | BAT85S 6개(키패드 4개, DRIVE 2개) |
| 고정 저항 | 470 Ω × 5, 1 kΩ × 3, 2.2 kΩ × 1, 10 kΩ × 6, 47 kΩ × 2, 68 kΩ × 2, 100 kΩ × 8 |
| I²C 풀업 | 모듈에 풀업이 없을 때만 4.7 kΩ × 2 |
| 커패시터 | 10 nF × 1, 15 nF × 1, 100 nF 세라믹 × 5, 1 µF 무극성 × 2 |
| 전해 커패시터 | 내압 10 V 이상. 4.7 µF × 2, 10 µF, 47 µF, 470 µF 각 1개 |

허브는 축 지름과 평평한 두 면 사이의 거리를 재고 주문한다. [도면 기준](https://www.nznelectronics.co.nz/apps/nzn/doc/28byj-48-stepper-motor-kit/46628889886816#page=3)은 5 mm와 3 mm다.

## 전원

| 전원 | 연결 |
| --- | --- |
| 어댑터 5 V | 분배 단자에서 XIAO USB-C, ULN2003, MAX98306, PCM5102A VIN, URM09, MCP6004, 74AHCT125, MAX7219로 분기 |
| XIAO 3.3 V | AS5600, MCP23017, ECHO, I²C 풀업 |
| GND | 모든 모듈의 전원 GND 공통 |

XIAO의 5 V 핀은 비워 둔다. **GPIO에 5 V를 넣지 않는다.** 각 IC의 100 nF는 전원 핀 가까이에 단다.

## 키패드와 모터

| MCP23017 핀 | 배선 |
| --- | --- |
| 1–4 (GPB0–3) | 적색, 녹색, 노란색, 청색 순서. 각 핀 → 470 Ω → LED 양극, 음극 → GND |
| 5–8 (GPB4–7) | ULN2003 IN1–IN4 |
| 9, 10 | 9번 3.3 V, 10번 GND. 두 핀 사이에 100 nF |
| 12, 13 | SCL, SDA |
| 15–17 | 모두 GND. 주소 `0x20` |
| 18 (RESET) | 10 kΩ → 3.3 V |
| 21–24 (GPA0–3) | 왼쪽부터 키패드 1–4열. 내부 풀업 입력 |
| 25–28 (GPA4–7) | 위부터 키패드 1–4행. 행마다 BAT85S 직렬 연결, 띠는 MCP23017 쪽 |
| 11, 14, 19, 20 | 미연결 |

- 한 행만 LOW로 두고 나머지는 HIGH로 유지한다. LOW인 열과 선택한 행의 교점이 눌린 키다. 키별 다이오드가 없으면 세 키 이상 동시 입력 시 오인식할 수 있다.
- GPB는 모터(상위 4비트)와 LED(하위 4비트) 상태를 합쳐 한 바이트로 쓴다.
- 28BYJ-48의 5핀 플러그를 ULN2003에 꽂는다. 470 µF 전해 커패시터의 +극은 드라이버의 5 V에, −극은 GND에 연결한다.
- [하프스텝](https://docs.circuit.rocks/motors/28byj-48/) 모드에서 초당 512스텝으로 시작해 받침판 10회전에 80초가 걸리도록 보정한다.

## AS5600

MCP23017과 I²C를 공유한다. `Wire.begin(D4, D5);` 직후 `Wire.setClock(400000);`으로 400 kHz를 설정한다. 풀업이 없으면 SDA와 SCL에 각각 4.7 kΩ을 거쳐 3.3 V를 연결한다.

- 주소 `0x36`, [RAW ANGLE](https://look.ams-osram.com/m/dea9085545cea895/original/AS5600_AB-POT_UG000378_1-00.pdf#page=9) `0x0C`, `0x0D`. 한 바퀴 내내 자석이 감지되는지 확인한다.
- 4095 → 0은 +1, 0 → 4095는 −1로 처리한 뒤 시계 방향이 양수가 되도록 부호를 맞춘다.
- 스크래치 중에는 `이동한 칸 수 × 8초 / 4096`만큼 루프 안에서 재생 위치를 옮긴다. 7.5 RPM으로 돌아오면 그 위치부터 오디오 시계로 재생한다.

## 도트 매트릭스

| XIAO | 74AHCT125 입력 → 출력 | MAX7219 |
| --- | --- | --- |
| D1, 10 kΩ으로 3.3 V 풀업 | 9 → 8 | 12번 LOAD |
| D6 | 2 → 3 | 1번 DIN |
| D7 | 5 → 6 | 13번 CLK |

| IC | 5 V | GND | 미연결 | 저항과 커패시터 |
| --- | --- | --- | --- | --- |
| 74AHCT125 | 13, 14 | 1, 4, 7, 10, 12 | 11 | 14번과 7번 사이에 100 nF |
| MAX7219 | 19 | 4, 9 | 24 | 18번과 5 V 사이에 68 kΩ. 전원 양단에 100 nF와 10 µF 병렬 |

[1088BS](https://www.hestore.eu/en/prod_getfile.php?id=11906#page=5)는 표시 면을 위로 두고 1번 핀을 왼쪽 아래에 맞춘다. 아래쪽은 왼쪽부터 1~8번, 위쪽은 16~9번이다. 괄호 안은 MAX7219 핀 번호다.

| 위치 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1088BS 행 양극 (위에서 아래) | 9 | 14 | 8 | 12 | 1 | 7 | 2 | 5 |
| MAX7219 SEG | A (14) | B (16) | C (20) | D (23) | E (21) | F (15) | G (17) | DP (22) |
| 1088BS 열 음극 (왼쪽에서 오른쪽) | 13 | 3 | 4 | 10 | 6 | 11 | 15 | 16 |
| MAX7219 DIG | DIG0 (2) | DIG1 (11) | DIG2 (6) | DIG3 (7) | DIG4 (3) | DIG5 (10) | DIG6 (5) | DIG7 (8) |

납땜 전 1088BS 단독으로 `3.3 V → 1 kΩ → 9번`, `13번 → GND`를 연결해 왼쪽 위 한 점이 켜지는지 확인한다. MAX7219는 디코딩을 끄고 8열 스캔, 최저 밝기로 시작한다.

## 오디오 회로

```text
PCM5102A → U1A → 저역 통과 필터 → U1B → DRIVE → RADIO → VOL → KILL → OUT
```

22,050 Hz 모노 음원을 선형 보간해 [44,100 Hz, 16비트 I²S](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf#page=25)로 출력한다. 좌우에 같은 신호를 보내고 L 출력만 사용한다.

### 입력과 초음파 필터

| 구간 | 배선 |
| --- | --- |
| PCM5102A | SCK는 GND. FMT, DEMP, FLT는 LOW, XSMT는 HIGH(3.3 V) |
| U1 전원 | 4번 5 V, 11번 GND. 사이에 100 nF |
| REF (2.5 V) | 5 V → 10 kΩ → REF → 10 kΩ → GND. REF와 GND 사이에 47 µF, +극은 REF 쪽 |
| 입력 U1A | DAC L → 1 µF → 100 kΩ → 3번. 3번 → 100 kΩ → REF. 1번과 2번 직결 |
| URM09 | +는 5 V, −는 GND, A는 U1 10번 |
| 센서 증폭 U1C | 9번 → 10 kΩ → GND. 8번 → 68 kΩ → 100 kΩ 트리머 → 9번 |
| NSL-32SR3 | 8번 → 470 Ω → LED 양극. 음극 → GND |
| 저역 통과 필터 | 1번 → 1 kΩ → 47 kΩ → 5번. 47 kΩ과 광커플러 저항부를 병렬 연결. 5번 → 10 nF → GND |
| 출력 U1B | 6번과 7번 직결. 7번에서 DRIVE로 출력 |

트리머 가운데 단자를 한쪽 끝과 묶고 52 kΩ부터 시작해 손과 센서 사이의 작동 거리를 맞춘다.

### 버튼과 볼륨

```text
U1 7번 ── (+) 4.7 µF ── 2.2 kΩ ── D ── 15 nF ── V ── VOL
```

| 버튼 | COM | NC (평소) | NO (누를 때) |
| --- | --- | --- | --- |
| DRIVE | D | 미연결 | NO와 GND 사이에 BAT85S 2개를 서로 반대 방향으로 병렬 연결 |
| RADIO | D | V | 미연결 |
| KILL | OUT | VOL 가운데 단자 | GND |

VOL의 시계 방향 끝은 V, 반대쪽은 GND에 연결한다. D와 OUT에 각각 100 kΩ을 하나씩 달아 GND로 연결한다.

### 스피커와 부저

MAX98306은 이득 점퍼를 빼고 6 dB, VOL 최소로 시작한다. 입력 L−와 R−는 GND에 연결한다. **스피커 출력의 −단자는 접지하거나 서로 연결하지 않는다.**

| 출력 | 배선 |
| --- | --- |
| 메인 스피커 | OUT → L+. 왼쪽 출력 한 쌍에 연결 |
| 진동 스피커 | SPDT 토글의 공통 단자 → R+. 선택 단자는 OUT과 GND. 오른쪽 출력 한 쌍에 연결 |
| 부저 입력 U1D | OUT → 1 µF → 12번. 12번 → 100 kΩ → REF |
| U1D 이득 | 13번 → 10 kΩ → REF. 13번 → 47 kΩ → 14번 |
| 부저 공통 출력 | 14번 → 4.7 µF → P. +극은 14번 쪽. P → 100 kΩ → GND |
| 부저 각각 | P → SPST 토글 → 1 kΩ → 부저 → GND. 부저 양단에 100 kΩ |
| 예비 단자 | OUT과 GND. 저음이 부족할 때만 액티브 스피커의 모노 LINE IN에 연결 |

진동 스피커는 얇은 판에 붙이고 고무 받침으로 턴테이블과 분리한다.
