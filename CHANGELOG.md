# 바뀐 점

버전은 `source/CMakeLists.txt`의 `PROJECT_VER` 한 곳에서 정합니다.

| 바꾸는 자리 | 언제 | 예 |
|---|---|---|
| 맨 뒤 | 오류만 고쳤을 때 | 0.1.0 → 0.1.1 |
| 가운데 | 기능을 넣거나 바꿨을 때 | 0.1.1 → 0.2.0 |
| 맨 앞 | 실제 보드와 페달에서 확인을 마친 첫 정식 버전 | 0.x → 1.0.0 |

맨 앞이 0이면 베타입니다.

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
