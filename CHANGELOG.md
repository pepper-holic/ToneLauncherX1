# 바뀐 점

버전은 `source/CMakeLists.txt`의 `PROJECT_VER` 한 곳에서 정합니다.

| 바꾸는 자리 | 언제 | 예 |
|---|---|---|
| 맨 뒤 | 오류만 고쳤을 때 | 0.1.0 → 0.1.1 |
| 가운데 | 기능을 넣거나 바꿨을 때 | 0.1.1 → 0.2.0 |
| 맨 앞 | 실제 보드와 페달에서 확인을 마친 첫 정식 버전 | 0.x → 1.0.0 |

맨 앞이 0이면 베타입니다.

## 다음 릴리스 · Unreleased

- Linux에서 Docker로 펌웨어를 빌드하고 USB로 기록할 수 있습니다. SDL2 시뮬레이터와 화면 없는 테스트도 지원합니다. (#2, #3)
- 앰프와 페달 그림을 LZ4로 압축하고 목록의 미리보기를 PSRAM에 캐시합니다. 새 그림과 목록을 쓰려면 앱과 스킨을 함께 설치하세요. (#6–8)
- JC3248W535와 Waveshare 3.5B의 가로 화면을 실험적으로 지원합니다. 두 보드의 빌드가 다릅니다. (#9)
- ToneNET 제목의 대소문자와 기호 차이를 보정하고, 브랜드와 모델이 분명한 경우와 808 부스터가 포함된 이름의 그림 선택을 개선했습니다. (#8, #10, #11)

- Build and flash over USB with Docker on Linux. Run the SDL2 simulator and headless tests. (#2, #3)
- Pictures use lossless LZ4 compression and the list caches preview rows in PSRAM. Install the matching app and skin pack together for updated artwork and previews. (#6–8)
- Experimental landscape support for JC3248W535 and Waveshare 3.5B, each with a separate build. (#9)
- ToneNET matching handles case and symbol variations and improves picture selection for clear brand/model pairs and names containing an 808 boost. (#8, #10, #11)

## 0.1.3 (2026-12-29)
- 프리셋 이름에 맞는 앰프 그림을 훨씬 잘 찾음. ToneNET에서 많이 쓰는 줄임말(TRCK, MRSH, FMAN 등), 오타 한 글자, 붙여 쓴 이름도 알아봄
- 비슷한 그림을 브랜드마다 대표 한두 장으로 줄이고, 새 앰프 그림 7장(베이스 앰프 3장 포함)을 넣음. 못 알아본 이름에는 "Tone Launcher X1" 앰프나 페달이 나옴. 직접 골라 둔 그림이 없어졌으면 비슷한 대표 그림이 나옴
- 그림의 색과 모양, 이름을 실제 앰프와 페달에 더 가깝게 고침
- 그림 고르는 화면을 클린, 크런치, 하이게인, 베이스, 페달 순으로 정리하고 같은 제조사는 이어서 보이게 함
- 마이크 화면(VIR)에서 마이크를 놓는 격자를 크게 넓힘
- 목록을 스크롤할 때 화면이 울렁거리지 않게, 다 그린 뒤 한 번에 보여 줌
- 새 그림은 USB로 설치해야 들어감. WiFi로 업데이트하면 새 앰프 대신 비슷한 그림이 나옴

In English:

- The picture fits the name of the preset much more often. Short names that are common on ToneNET (TRCK, MRSH, FMAN and others), one wrong letter and names without spaces are understood too
- Similar pictures were reduced to one or two for each brand, and seven new amps, three of them for bass, were added. Names that aren't recognized get a "Tone Launcher X1" amp or pedal. If a picture that you chose is gone, a similar one is shown
- Colors, shapes and names of the pictures are closer to the real amps and pedals
- The list of pictures goes from clean to high gain, bass and pedals, with the same maker side by side
- The grid for the microphones (VIR) is much larger
- Lists don't wobble while they scroll, each frame is shown when it is complete
- The new pictures need an installation over USB. After an update over WiFi a similar picture is shown for the new amps

## 0.1.2 (2026-12-29)
- 페달을 빨리 뽑았다 꽂으면 컨트롤러가 다시 시작할 수 있던 오류 수정
- WiFi에 연결했던 폰이 켜고 1분 안에 나가면 컨트롤러가 다시 시작하거나 멈출 수 있던 오류 수정. 이 수정은 PC에서만 시험했고 보드에서는 아직 확인하지 않음
- 폰 두 대 중 한 대만 나가도 WiFi가 꺼지던 오류 수정
- 페달과 톤이 다를 때 할 일의 저장된 값이 망가졌으면 "물어보기"로 되돌림
- 톤 데이터를 다시 불러올 때 전에 쓰던 메모리를 돌려줌
- 리눅스와 Docker에서 펌웨어와 시뮬레이터 빌드

In English:

- Fixed: the controller could restart when the pedal was quickly unplugged and plugged in again
- Fixed: the controller could restart or stop when a phone left the WiFi within the first minute. This was tested on a computer only, not on the board yet
- Fixed: the WiFi went off for both phones when one of two left
- A damaged setting for what to do when the tones differ goes back to "Ask"
- Memory is given back before the tones are loaded again
- The firmware and the simulator can be built on Linux and with Docker

## 0.1.1 (2026-12-29)
- 웹에서 설정 백업을 복원하면 세트리스트나 즐겨찾기가 저장되지 않아, 전원을 껐다 켜면 사라질 수 있던 오류 수정
- 저장된 프리셋 순서에 같은 프리셋이 두 번 있으면 기본 순서로 되돌림
- README에서 연 설치 페이지가 README와 같은 언어로 열림

In English:

- Fixed: after a backup of the settings was restored on the web page, the setlist or the favorites could be missing after the next power off
- A stored preset order that has the same preset twice goes back to the normal order
- The install page opens in the language of the README it was opened from

## 0.1.0 (2026-12-28)
첫 베타입니다. Tonex Controller 개발 버전(a9c669b)에서 포크했습니다.

- 새 화면: 신호 체인, 노브, 그래프(EQ, Gate, Comp, Delay, Reverb), Mics, 공연 모드, 화면 잠금, 도움말
- Scenes, Boost, Tap tempo, 즐겨찾기, 세트리스트, 되돌리기, 톤 저장과 초기화(이펙트만, 프리셋 전체), 톤 백업
- 페달과 컨트롤러의 톤이 다르면 알리고 고르기, 갑자기 꺼져도 Boost와 톤 기억, 문제 기록
- 메인과 설정 화면에서 Scene 고르기와 저장, 공연 모드에서는 고르기만. 톤 백업과 복원은 Global의 "기기"
- 프리셋 메모를 화면 한글 자판이나 웹에서 적기(한글 21자, 영문 63자)
- 공연 모드에서 초콜릿 A+B, C+D로 이전, 다음 프리셋
- 초콜릿 버튼에 Boost, Scene, 이펙트 같은 기능 지정, 끊긴 블루투스 다시 연결
- 새 웹 설정 화면, 설정 백업, WiFi 펌웨어 업데이트
- 브라우저에서 버튼으로 굽는 설치 페이지
- 프리셋 이름으로 앰프 그림 고르기, 토글스위치와 모델 버튼, 노브를 두 번 누르면 처음 값
- 한국어와 영어 (LCD, 웹, 설치 페이지, 설명서)
- 설명서에 누를 곳을 표시한 "따라 하기" 8가지, 초콜릿 연동 설정 방법
- 페달 통신, WiFi 설정, 프리셋 순서, 프리셋을 바꾸자마자 누른 Scene, 쓰던 메모가 지워지는 오류 수정
- ToneX One과 Waveshare 4.3B만 남기고 다른 페달과 다른 보드용 코드를 정리

In English: the first beta, forked from the development version a9c669b of Tonex Controller.

- New screens: signal chain, knobs, graphs (EQ, Gate, Comp, Delay, Reverb), Mics, performance mode, screen lock, help
- Scenes, Boost, tap tempo, favorites, setlist, undo, backup of the tones, reset
- Asks which tone to use if pedal and controller differ, remembers Boost and tones after a sudden loss of power, log of problems
- Scenes can be used and saved on the main screen and in the settings, performance mode only uses them. Backup of the tones is in "Device" on the Global page
- A+B and C+D of a Chocolate are the previous and the next preset in performance mode
- Functions such as Boost, scenes and effects for the buttons of a Chocolate, lost Bluetooth connections come back
- New web settings page, backup of the settings, firmware update by WiFi
- Install page that flashes the board from the browser
- Pictures that fit the amp in the name of a preset, toggle switches and model buttons, two taps on a knob bring its first value back
- Korean and English (LCD, web, install page, manual)
- Eight step by step pages in the manual that show where to tap and how to set up a Chocolate
- Fixes in the communication with the pedal, the WiFi settings, the preset order, scenes tapped right after changing the preset, and notes that were replaced while typing
- Only the ToneX One and the Waveshare 4.3B are left, code for other pedals and boards was removed
