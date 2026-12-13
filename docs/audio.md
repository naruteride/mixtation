# 오디오 회로 설계

```text
DAC0 → U1A → 저역 통과 필터 → U1B → DRIVE → RADIO → VOL → KILL → OUT
```

## 부품

| 부품 | 규격 | 수량 |
| --- | --- | ---: |
| 초음파 센서 | [URM09 아날로그 출력형 SEN0307](https://wiki.dfrobot.com/sen0307/) | 1 |
| 광커플러 | [NSL-32SR3](https://www.advancedphotonix.com/wp-content/uploads/2022/03/DS-NSL-32SR3.pdf) | 1 |
| 연산증폭기 U1 | [MCP6004-I/P, DIP-14](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6001-1R-1U-2-4-1-MHz-Low-Power-Op-Amp-DS20001733L.pdf) | 1 |
| 쇼트키 다이오드 | [BAT85S](https://www.vishay.com/docs/85513/bat85s.pdf) | 2 |
| 스테레오 앰프 | [MAX98306 모듈](https://www.adafruit.com/product/987) | 1 |
| 메인 스피커 | [4 Ω 3 W](https://www.adafruit.com/product/1314) | 1 |
| 진동 스피커 | [Dayton DAEX19CT-4, 4 Ω 5 W](https://daytonaudio.com/product/1174/daex19ct-4-coin-type-19mm-exciter-5w-4-ohm) | 1 |
| [수동 피에조 부저](https://www.murata.com/~/media/webrenewal/support/library/catalog/products/k70e.ashx?la=en-us#page=101) | PKM22EPPH2001-B0(2 kHz), PKM13EPYH4000-A0(4 kHz) | 각 1 |
| 순간식 버튼 | SPDT, 기존 접점이 먼저 끊기는 형식 | 3 |
| 유지형 토글 | 진동 스피커용 SPDT 1개, 부저용 SPST 2개 | 3 |
| 가변저항 | VOL용 10 kΩ 로그형, 거리 보정용 100 kΩ 트리머 | 각 1 |
| 저항 | 470 Ω × 1, 1 kΩ × 3, 2.2 kΩ × 1, 10 kΩ × 4, 47 kΩ × 2, 68 kΩ × 1, 100 kΩ × 6 | 18 |
| 커패시터 | 10 nF, 15 nF, 100 nF, 1 µF, 47 µF 각 1개와 4.7 µF 2개 | 7 |

## 전원

센서, U1, 앰프에 5 V를 공급한다. 앰프와 모터는 GIGA 전원 핀을 거치지 않도록 별도로 배선하고 신호 GND는 GIGA와 공유한다.

U1의 4번은 +5 V, 11번은 GND다. 두 핀 사이에 100 nF를 최대한 가깝게 단다.

## 초음파 필터

| 구간 | 배선 |
| --- | --- |
| 센서 | URM09의 +는 5 V, −는 GND, A는 U1 10번 |
| 센서 증폭 U1C | 9번 → 10 kΩ → GND. 8번 → 68 kΩ → 100 kΩ 트리머 → 9번 |
| 광커플러 LED | 8번 → 470 Ω → LED 양극. 음극은 GND |
| 입력 U1A | GIGA DAC0 → 3번. 1번과 2번 직결 |
| 저역 통과 필터 | 1번 → 1 kΩ → 47 kΩ → 5번. 광커플러 저항부는 47 kΩ 양단에 병렬 연결. 5번 → 10 nF → GND |
| 출력 U1B | 6번과 7번 직결. 7번에서 DRIVE로 출력 |

트리머 가운데 단자를 한쪽 끝과 묶고 52 kΩ에서 시작한다. 하이햇을 반복하면서 손을 내릴 때 고음이 줄어드는 거리를 맞춘다. 센서 A의 예상 전압은 10 cm에서 0.096 V, 30 cm에서 0.288 V다.

## DRIVE, RADIO, VOL

```text
U1-7 ── (+) 4.7 µF ── 2.2 kΩ ── D ── 15 nF ── V ── VOL
```

D와 GND 사이에 100 kΩ을 단다. 4.7 µF의 +극은 U1 7번 쪽이다.

| 부품 | 연결 |
| --- | --- |
| DRIVE | COM은 D에 연결한다. NO와 GND 사이에 BAT85S 두 개를 병렬로 달고 띠 방향을 서로 반대로 둔다. |
| RADIO | COM은 D, NC는 V에 연결한다. 버튼을 누르면 15 nF를 우회하던 접점이 열린다. |
| VOL | 양 끝은 V와 GND, 가운데 단자는 KILL의 NC에 연결한다. |

## KILL

킬스위치는 VOL 뒤, 앰프와 부저로 신호가 갈라지기 전에 둔다.

| 접점 | 연결 |
| --- | --- |
| COM | 공통 출력 OUT |
| NC (평소) | VOL 가운데 단자 |
| NO (누를 때) | 신호 GND |

OUT과 GND 사이에 100 kΩ을 단다. 버튼을 누르면 OUT이 접지돼 네 출력이 함께 끊긴다.

## 스피커

| 앰프 입력 | 연결 | 앰프 출력 |
| --- | --- | --- |
| L+ | OUT | 왼쪽 출력 한 쌍에 메인 스피커 |
| R+ | SPDT 토글의 공통 단자. 두 선택 단자는 OUT과 GND | 오른쪽 출력 한 쌍에 진동 스피커 |

입력 L−와 R−는 GND에 연결한다. **스피커 출력의 −단자는 접지하거나 서로 연결하지 않는다.**

앰프 이득은 6 dB, VOL은 최소로 두고 시작한다. 진동 스피커는 얇은 합판이나 플라스틱판에 붙이고 고무 받침으로 턴테이블과 분리한다. 외부 앰프를 쓰면 OUT과 GND를 모노 LINE IN에 연결한다.

## 부저

| 구간 | 배선 |
| --- | --- |
| 기준 전압 | 5 V → 10 kΩ → REF → 10 kΩ → GND. REF와 GND 사이에 47 µF를 달고 +극은 REF에 연결 |
| U1D 입력 | OUT → 1 µF → 12번. +극은 12번 쪽. 12번 → 100 kΩ → REF |
| U1D 이득 | 13번 → 10 kΩ → REF. 13번 → 47 kΩ → 14번 |
| 공통 출력 | 14번 → 4.7 µF → P. +극은 14번 쪽. P → 100 kΩ → GND |
| 부저별 배선 | P → SPST 토글 → [1 kΩ](https://www.murata.com/support/faqs/sound/sounder/char/sch0001) → 부저 → GND. 부저마다 양단에 100 kΩ 연결 |
