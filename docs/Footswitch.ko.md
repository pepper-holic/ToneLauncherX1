# 직접 단 풋스위치 설정

[English](Footswitch.md)

4.3B와 3.5인치 보드에 직접 단 풋스위치로 프리셋, Scene, Boost를 사용하는 방법입니다. **Scene과 Boost 지정은 0.2.2부터** 됩니다. 그 이전 버전은 프리셋과 이펙트만 됩니다.

## 연결 방법 선택

| 보드 | 보드에 직접 | SX1509 확장 보드 |
|---|---|---|
| Waveshare 4.3B | 2개까지 | 16개까지 |
| JC3248W535 (3.5인치) | 4개까지 | 16개까지 |
| Waveshare 3.5B | 4개까지 | 16개까지 |
| 웹 메뉴 | **풋스위치** | **외부 풋스위치** |

- 누르는 동안만 연결되는 **모멘터리** 스위치를 사용하세요. 눌러서 고정되는 래칭 스위치는 안 됩니다.
- 배선할 때는 전원을 모두 끄세요.
- 톤엑스원 본체의 풋스위치는 스위치 수에 넣지 않습니다. 그대로 사용하면 됩니다.

## 방법 1: 보드에 직접 연결

스위치의 한쪽을 아래 단자에, 반대쪽을 GND에 연결합니다.

| 보드 | 1번 | 2번 | 3번 | 4번 |
|---|---|---|---|---|
| [4.3B](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare4.3B.md#footswitches) | DI0 | DI1 | - | - |
| [JC3248W535](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_JC3248W535.md#footswitches) | GPIO5 | GPIO6 | GPIO7 | GPIO15 |
| [Waveshare 3.5B](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare3.5B.md#footswitches) | GPIO38 | GPIO39 | GPIO40 | GPIO41 |

보드 이름을 누르면 원본 프로젝트의 배선도가 열립니다.

**4.3B**는 DI0, DI1 옆의 GND를 사용하고 VIN에는 연결하지 마세요. **1번을 8초 넘게 누르면 컨트롤러 설정이 초기화됩니다.** 3.5인치는 초기화되지 않습니다.

![4.3B 풋스위치 배선](wiring-43b-footswitch.png)

## 방법 2: SX1509 확장 보드에 연결

[SparkFun SX1509 보드](https://www.sparkfun.com/sparkfun-16-output-i-o-expander-breakout-sx1509.html)가 필요합니다. 다른 칩을 쓴 확장 보드는 안 됩니다.

### 1. 주소 변경

SX1509 뒷면의 ADD0, ADD1에서 **0 쪽의 가는 선을 자르고 1 쪽을 납땜**합니다. 주소가 0x71이 됩니다.

![SX1509 주소 설정](https://github.com/user-attachments/assets/84030e88-f6e7-4fc0-8230-3fff6dc1235a)

### 2. SX1509와 보드 연결

| SX1509 | 4.3B 단자 | JC3248W535 | Waveshare 3.5B |
|---|---|---|---|
| 3V3 | VOUT | 3.3 V | 3.3 V |
| GND | I2C 쪽 GND | GND | GND |
| SCL | SCL | GPIO17 | GPIO7 |
| SDA | SDA | GPIO18 | GPIO8 |

**3V3에 연결할 단자가 3.3 V인지 먼저 전압을 재세요.** 4.3B의 VOUT은 보드의 저항 위치에 따라 3.3 V나 5 V가 나옵니다. 5 V를 연결하면 SX1509가 고장 날 수 있습니다.

배선도(원본 프로젝트):

| 4.3B | JC3248W535 | Waveshare 3.5B |
|---|---|---|
| [![4.3B와 SX1509](https://github.com/user-attachments/assets/0cfaa971-6afc-41d9-9ee7-74fc7572e22d)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare4.3B.md#footswitches_ext) | [![JC3248W535와 SX1509](https://github.com/user-attachments/assets/6f99255a-0b11-4f05-a92f-8996177533b5)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_JC3248W535.md#footswitches_ext) | [![Waveshare 3.5B와 SX1509](https://github.com/user-attachments/assets/b41df9c1-a013-4ab5-a47c-96d3bce64b41)](https://github.com/Builty/TonexOneController/blob/main/HardwarePlatform_Waveshare3.5B.md#footswitches_ext) |

### 3. 스위치 연결

1번 스위치는 입력 **0**, 2번은 **1**, 3번은 **2**, 4번은 **3**에 연결합니다. 이후도 같은 순서입니다. 스위치의 반대쪽은 SX1509의 GND에 연결합니다.

## 웹 설정

1. 전원을 켜고 60초 안에 폰을 WiFi `TonexConfig`에 연결합니다.
2. 브라우저에서 `http://tonex.local`을 엽니다. 안 열리면 모바일 데이터를 끄거나 `http://192.168.4.1`을 엽니다.
3. 직접 연결했으면 **풋스위치**, SX1509에 연결했으면 **외부 풋스위치**를 엽니다.
4. SX1509는 I2C 주소를 **0x71**로 둡니다.
5. 프리셋 스위치 배치를 **사용 안 함**으로 변경합니다.
6. 스위치 수에 맞는 아래 표대로 지정하고 **저장 후 재시작**을 누릅니다.

값 칸의 "-"는 선택할 값이 없다는 뜻입니다.

### 스위치 2개

| 줄 | 스위치 | 기능 | 값 1 | 값 2 |
|---|---|---|---|---|
| FX1 | 1번 스위치 | PRESET UP | - | - |
| FX2 | 2번 스위치 | SCENE | 1 | 2 |

### 스위치 4개

| 줄 | 스위치 | 기능 | 값 1 | 값 2 |
|---|---|---|---|---|
| FX1 | 1번 스위치 | PRESET UP | - | - |
| FX2 | 2번 스위치 | PRESET DOWN | - | - |
| FX3 | 3번 스위치 | SCENE | 1 | 2 |
| FX4 | 4번 스위치 | SCENE | 3 | 3 |

4번을 Boost로 쓰려면 기능을 **BOOST**로 선택하세요.

### 스위치 6개 (SX1509)

| 줄 | 스위치 | 기능 | 값 1 | 값 2 |
|---|---|---|---|---|
| FX1 | 1번 스위치 | PRESET UP | - | - |
| FX2 | 2번 스위치 | PRESET DOWN | - | - |
| FX3 | 3번 스위치 | SCENE | 1 | 1 |
| FX4 | 4번 스위치 | SCENE | 2 | 2 |
| FX5 | 5번 스위치 | SCENE | 3 | 3 |
| FX6 | 6번 스위치 | BOOST | - | - |

FX는 직접 연결에서 4개, SX1509에서 8개까지 지정할 수 있습니다. 스위치가 더 많으면 프리셋 스위치 배치도 함께 사용하세요. 배치는 1번 스위치부터 차지하므로 FX에는 그 뒤의 번호를 지정합니다. 예를 들어 1x4를 선택하면 FX는 5번부터입니다.

## Scene 사용

- 스위치를 쓰기 전에 프리셋마다 Scene을 저장하세요. 1은 Rhythm, 2는 Lead, 3은 Solo입니다.
- 값 1과 값 2가 다르면 밟을 때마다 두 Scene을 번갈아 불러옵니다. 같으면 그 Scene 하나만 불러옵니다.
- 직접 단 스위치의 기능은 공연 모드에서도 같습니다.

## 안 될 때

| 증상 | 확인할 것 |
|---|---|
| 목록에 SCENE, BOOST가 없음 | 0.2.2보다 이전 버전입니다. 업데이트하세요 |
| 밟아도 저장된 것이 없다고 나옴 | 그 프리셋에 Scene을 저장하세요 |
| Boost가 안 켜짐 | 전체 볼륨이 이미 최대입니다. 조금 내리세요 |
| 스위치가 지정한 기능 대신 프리셋을 선택함 | 프리셋 스위치 배치를 "사용 안 함"으로 변경하세요 |
| SX1509 스위치가 모두 안 됨 | "외부 풋스위치"에서 설정했는지, 주소(0x71)와 SDA, SCL, GND 연결이 맞는지 확인하고 재시작하세요 |
