# 앰프·페달 그림 선택과 스킨 제작

[English](ToneNET.en.md) · [전체 그림](../../docs/skins.md) · [개발 이력과 과거 측정](ToneNET-history.md)

세 보드가 같은 표와 스킨 파일을 사용합니다. 아래 수치는 원본 `1b98fb1`의 `16bit/skins.bin` 기준입니다. 일반 빌드는 저장소에 있는 파일만 사용하며 ToneNET 접속이나 원본 CSV가 필요 없습니다.

## 프리셋 이름에서 그림까지

1. `skin_choice.c`가 프리셋 **원래 이름**과 같은 수동 선택을 먼저 찾습니다. `scenes` 파티션에 최근 40개까지 저장합니다. ‘이름으로’를 누르면 이 항목이 지워집니다.
2. `skin_match.c`가 영문과 숫자를 단어로 나눠 기존 TONEX 이름표(`skin_names.c`)를 확인합니다. 일치하면 여기서 끝납니다.
3. `skin_words.c`의 순서대로 키워드를 찾습니다. 실패하면 비슷한 브랜드, 대소문자 경계를 추가로 나눈 단어를 시도합니다. 그래도 없으면 페달 또는 앰프 기본 그림을 후보로 둡니다.
4. `ToneCorrectable`에 포함된 후보나 단독 `808` 규칙이 선택된 경우만 제목 표를 조회합니다. `TS808`, `OD808`은 별도 규칙을 유지합니다. UTF-8로 33바이트까지 원문 예외를 먼저 찾고, 없으면 정규화 키를 찾습니다. 둘 다 없으면 후보를 유지합니다.
5. `skin_merge.c`의 `Merged`가 통합된 ID를 표시할 그림으로 바꿉니다. 구형 팩에서 지원하지 않는 일부 ID는 `Older`로 대체됩니다.

## 표 생성과 실행 시점의 차이

`tonenet.py`의 `model_skin`과 `refine_models`는 PC에서 표를 만들 때만 실행됩니다. 기존 표에 있는 앰프 전용 제목에서 등록된 브랜드 하나와 해당 모델이 함께 확인되면 계열을 보정합니다. 같은 계열의 세부 그림, 여러 등록 브랜드가 섞인 제목, `Fractal`·`SYN`·`Synergy`·`M/B` 등은 그대로 둡니다.

| Preset | Skin |
|---|---|
| Friedman® BE-100 Deluxe HBE | `FRIEDMANN` |
| Plattinos MASA 2C+ 808 | `MESAMARKWOOD` |
| TS808 | `IBANEZGREEN` |
| UR Vintage creamy VOX AC 30 | `AC30` |

영문 대소문자, ASCII 공백과 문장부호, ®·™ 등 지정 기호의 차이를 줄이고 숫자와 한글은 유지합니다. 원문 4,694개가 정규화 키 4,614개와 원문 예외 45개로 저장됩니다. 예를 들어 `Krank Rev 1`과 `KRANK REV1`처럼 정규화하면 다른 그림이 겹치는 제목은 원문으로만 조회합니다. 두 표 모두 정렬된 32비트 FNV-1a 해시를 이진 검색하므로 새 이름에서 해시 충돌은 가능합니다.

## 플래시와 PSRAM

| 항목 | 크기 |
|---|---:|
| 선택 가능한 그림 / 내부 ID | 85 / 102 |
| 중복 제외 원본 → LZ4 블록 | 12,064,105 → 2,998,009 B (−75.15%) |
| TLZ4 + 인덱스와 정렬 포함, ROW1 전까지 | 3,000,444 B |
| ROW1 · 23 × (776 × 84 × 2 + 8) | 2,998,648 B |
| `skins.bin` | 5,999,092 B |
| 파티션 여유 | 2,192,908 / 8,192,000 B |
| PSRAM · 8 × 776 × 84 × 2 | 1,042,944 B |

75.15%는 개별 그림 블록만 비교한 값입니다. 전체 파일에는 목록 미리보기도 포함됩니다. 마지막 행의 빈칸과 자동 선택에는 ID 255를 씁니다. `TLZ4` 버전 1은 앞 800바이트를 호환용으로 두고 각 ID에 위치, 압축 길이, 원본 길이, CRC32를 리틀 엔디언 32비트로 저장합니다. 그림 하나씩 무손실 복원하며 공유 ID는 같은 블록을 가리킵니다.

`ROW1`은 4열 RGB565 미리보기입니다. 다섯 분류마다 새 행에서 시작합니다. `display_skin_list.c`는 보이는 행부터 읽고 인접 행을 미리 준비합니다. 8행 캐시 용량은 전체 힙 사용량과 다릅니다. 메모리가 부족하거나 순서가 다르거나 행 검증이 실패하면 개별 그림에서 축소합니다. 앱만 OTA로 갱신하면 기존 팩이 남습니다. 새 그림과 캐시 데이터가 필요하면 같은 빌드의 앱과 팩을 함께 설치하세요.

## 그림 추가와 검증

1. `source/main/control.h`의 `enum Skins` 끝에 ID를 추가합니다. 기존 순서를 유지하고 `16bit/build_skins.py`의 `files`도 맞춥니다. `MERGED`와 `skin_merge.c`의 대응을 확인합니다.
2. `generator/`의 앰프 또는 페달 도안을 등록합니다. `generate.py`는 NumPy, Pillow와 `parts.py`의 글꼴을 사용합니다. 인자 없이 실행하면 전체를 다시 그리므로 수정한 이름만 지정하고 변경 파일을 검토하세요.
3. `skin_order.c`에서 표시할 위치를 정하고 `skin_words.c`의 구체적인 규칙을 일반 규칙 앞에 둡니다. `simulator/skin_tests.c`에 새 모델과 오인식 방지 사례를 넣고 갤러리도 갱신합니다.
4. 시스템 liblz4 또는 Python lz4를 설치하고 저장소 루트에서 실행합니다. 시뮬레이터 설정은 [여기](../../simulator/README.md)를 참고하세요.

```bash
python3 source/skin_images/16bit/build_skins.py
cmake --build simulator/build --parallel 8
ctest --test-dir simulator/build -R '^(module_tests|ui|ui_compact)$' --output-on-failure
```

## 선택 사항 · 로컬 자료로 표 재생성

Python 3.9 이상과 아래 비공개 입력 파일이 있는 경우에만 실행하세요. `--generate`는 `source/main/skin_tonenet.inc`를 덮어씁니다. 원본 CSV 없이도 위 테스트는 가능합니다.

- `FYI/ESP32_ToneNET/amp_catalog.inc`
- `FYI/ESP32_ToneNET/images.csv`
- `FYI/03_most_liked_10000.csv`
- `FYI/ToneNET_20261230/03_most_liked_1024.csv`

```bash
python3 source/skin_images/tonenet.py --generate
python3 source/skin_images/tonenet.py
python3 source/skin_images/tonenet.py --full
```

기본 평가는 1,024건, `--full`은 10,000건입니다. 전체 자료 중 규칙으로 브랜드와 모델을 구분한 296건에서 294건이 해당 계열과 일치했습니다. 같은 자료로 표를 만들었으므로 새 제목에 대한 정답률로 해석할 수 없습니다. 업로더가 고른 그림과의 일치율은 별도 지표입니다.
