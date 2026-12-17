# STM32 3-Floor Elevator

**STM32 기반 3층 엘리베이터 제어 시스템 · Embedded Firmware / Sensor Processing**

3층 엘리베이터 모형의 위치 감지와 운행 제어에 초음파 거리 표시 안정화, LCD·부저 안내 및 UART 기반 PC GUI를 통합한 프로젝트입니다.

`NUCLEO-F411RE` · `C` · `STM32 HAL` · `EXTI` · `Timer` · `PWM` · `I2C` · `UART` · `Python`

**2인 팀 프로젝트** · 2026.11 · 출력 및 통신 담당 · 11월 9일 발표자료 기준

[실물 시연](#1-demo) · [개인 기여도](#2-contribution) · [시스템 설계](#3-system-architecture) · [검증 결과](#6-verification--results) · [빌드 가이드](docs/build.md)

| 거리 처리 로직 | MCU–PC 프로토콜 호환성 | MCU 재빌드 | 원본 보존 |
| :---: | :---: | :---: | :---: |
| **13/13 PASS** | **21/21 PASS** | **PASS** | **148/148 일치** |
| PC 단위 테스트 | 모의 HAL 연동 검증 | 0 errors, 1 warning | 선별 파일 SHA-256 |

**핵심 설계 판단:** 중앙값·이동 방향 기반 거리 표시와 MCU C–Python 프로토콜 호환성 검증.

**핵심 코드:** [거리 처리](Core/Src/ap/service/ruler/ruler.c) · [LCD 출력](Core/Src/ap/service/display/display.c) · [PC 프로토콜](pc_app/protocol.py)

**Notion:** [프로젝트 상세 및 PDF](https://slender-abacus-67e.notion.site/4375d7e0a4f0811baf8def5e29010f86) · [전체 포트폴리오](https://slender-abacus-67e.notion.site/Engineering-Portfolio-4315d7e0a4f0806fae59e16c27ac04a9)  
**검증 자료:** [상세 기록](docs/results/verification.md) · [빌드 가이드](docs/build.md)

## 1. Demo

**[실물 시연 영상 (MP4 원본 다운로드)](https://github.com/jaekyung-song/stm32-3floor-elevator/releases/download/v1.0.0/elevator-demo.mp4)** · [Release v1.0.0](https://github.com/jaekyung-song/stm32-3floor-elevator/releases/tag/v1.0.0)

[![STM32 3층 엘리베이터 실물](docs/images/elevator-featured.jpg)](docs/images/elevator-model.jpg)

[실제 모형 사진 원본](docs/images/elevator-model.jpg) · [PC GUI 화면](docs/images/gui-demo.jpg)

11월 발표자료에 포함된 사진입니다. 대표 이미지는 원본 비율을 유지하여 4:3 화면에 맞춘 미리보기이며, 원본 사진은 별도로 보존했습니다.

2026년 11월 제작 당시의 시연 영상입니다. 일반 Git 파일 용량 제한을 초과하여 Release 자산으로 등록했으며, 원본과 파일 크기(112,297,073 bytes) 및 SHA-256 해시가 일치합니다. 기본 운행, 중간 정차 및 재출발, PC GUI 연동을 확인할 수 있습니다.

## 2. Contribution

| 구분 | 담당 범위 |
| --- | --- |
| **개인 · 출력 및 통신** | [거리 측정 및 필터링](Core/Src/ap/service/ruler/ruler.c), [LCD 출력 통합](Core/Src/ap/service/display/display.c), [부저 알림](Core/Src/ap/service/sound/sound.c), [UART 요청·응답 연동](Core/Src/ap/service/remote/remote.c), [PC GUI](pc_app/) |
| **팀원 · 입력 및 제어** | [운행 FSM 및 호출 처리](Core/Src/ap/service/elevator/elevator.c), 포토인터럽터, 층 LED, 스텝모터 제어 |
| **공동 통합** | [Application 루프 및 EXTI 분배, 방향 연동](Core/Src/ap/ap_main.c), 하드웨어 및 기능 통합 |
| **기존 활용** | STM32 HAL, CMSIS 및 실습 기반 주변장치 드라이버 |

발표자료의 역할 구분에 근거한 기능별 담당 범위입니다. 모든 관련 함수 또는 드라이버를 독자 작성했다는 의미는 아닙니다.

> **설계 차별점** — 거리 표시와 실제 층 정지를 분리하고, 중앙값·이동 방향으로 거리 표시를 안정화했습니다. LCD 줄 캐싱으로 중복 출력을 줄였으며, UART 수신과 명령 처리를 큐로 분리하여 MCU–PC 통신을 구성했습니다. 각 기능은 원본 코드 및 검증 기록으로 확인할 수 있습니다.

## 3. System Architecture

```mermaid
flowchart TD
    BTN[Floor buttons] --> E[Elevator FSM]
    PH[Photo interrupters] --> EX[EXTI callback]
    EX --> P[Photo sensor driver] --> E
    E --> M[Stepper motor]
    E --> LED[Floor LEDs]
    E --> S[Sound service] --> B[TIM1 PWM buzzer]
    US[HC-SR04] --> EX
    EX --> H[HC-SR04 driver / TIM10] --> R[Ruler service]
    E -->|Direction via ap_main| R
    DHT[DHT11] --> T[TempHumid]
    RTC[DS3231] --> C[TimeClock]
    E --> D[Display]
    R --> D
    T --> D
    C --> D
    D --> LCD[I2C LCD]
    PC[Python GUI] <-->|USART2| U[UART packet parser]
    U --> Q[RX packet queue] --> REM[Remote service]
    REM --> E
    R --> REM
    T --> REM
    C --> REM
    REM --> U
```

`ap_main()`의 Super Loop에서 각 서비스를 순차 호출합니다. 주기 확인은 주로 `HAL_GetTick()`을 사용하고, 센서·UART 수신은 인터럽트를 활용합니다. DHT11과 일부 I2C·UART 드라이버는 차단 동작을 포함하므로 전체가 완전한 비차단 구조는 아닙니다.

## 4. Hardware & Configuration

| 항목 | 사양 |
| --- | --- |
| MCU / Clock | STM32F411RET6 / 100 MHz |
| 개발 환경 | STM32CubeIDE, CubeMX 6.18.1, STM32Cube FW_F4 V1.28.3 |
| 구동 | 28BYJ-48 스텝모터 (발표자료) |
| 층 감지 | 포토인터럽터 3개 / EXTI 상승 에지 |
| 거리 | HC-SR04 / TIM10 1 μs tick / EXTI 양 에지 |
| 환경·표시 | DHT11, DS3231, 16×2 LCD / I2C1 100 kHz |
| 소리 | TIM1 CH4 PWM |
| PC 통신 | USART2 115200 bps, 8N1 / Python, Tkinter, PySerial |

[핀 매핑 및 재빌드 방법](docs/build.md)

## 5. Design & Implementation

### Distance processing — 개인 담당

```mermaid
flowchart TD
    A[Trigger attempt every 30 ms] --> B[Echo duration / TIM10]
    B --> C[Valid echo to integer cm]
    C --> D[100 ms sample window]
    D --> E{Samples}
    E -->|None| N[Unknown distance]
    E -->|All equal| F[Candidate]
    E -->|At least 3 and not equal| G[Median of last 3] --> F
    E -->|Two different| H[Keep previous]
    F --> I{Direction-compatible?}
    I -->|Yes or unknown previous| J[Update display]
    I -->|No| H
```

- `echo_us × 17 / 1000` 정수 연산으로 cm를 계산합니다.
- 30 ms 측정 시도, 100 ms 판단 창, 최대 8개 샘플 버퍼를 사용합니다.
- 상승 시 감소 후보, 하강 시 증가 후보를 제외합니다. 정지 시 방향 제한을 적용하지 않습니다.
- 초음파는 거리 표시용입니다. 실제 층 도착 및 정지는 포토인터럽터로 판단합니다.

### LCD & sound — 개인 담당

`display` 서비스에서 층·거리·온습도·시각 값을 모아 16자 단위 문장을 구성하고 이전 줄과 다를 때만 LCD에 전송합니다. 화면 갱신 확인은 100 ms, 하단 페이지 전환은 5초 간격입니다. 부저는 TIM1 PWM으로 수락음과 도착음을 구분하며, 도착음 시퀀스 중 호출음은 무시합니다.

### UART & PC GUI — 개인 담당

| Frame | SOF | LEN | CMD | Payload | CKSUM |
| --- | --- | --- | --- | --- | --- |
| 내용 | `0xAA` | 1 + N | 명령 | N bytes | `(LEN + CMD + sum(payload)) & 0xFF` |

수신 파서는 LEN 1–15를 허용합니다. 인터럽트에서 유효 프레임을 큐에 저장하고 메인 루프에서 처리합니다. GUI는 수신 스레드와 UI 스레드를 큐로 분리합니다. 운행 상태는 200 ms마다, 온습도·시간은 1초마다 조회를 시도하며 응답 타임아웃은 500 ms입니다. 이동 요청 응답과 실제 도착 상태는 구분합니다.

[명령 및 응답 명세](docs/protocol.md)

### Elevator FSM — 팀원 담당

`HOMING`, `IDLE`, `MOVING`, `DOOR` 상태를 사용합니다. 시작 시 위치를 확인하거나 아래 방향으로 탐색하고, 진행 방향 앞쪽의 유효한 요청을 받아 중간 정차합니다. 도착 대기 상태(`DOOR`)는 2초간 정차하는 논리 상태이며 물리적 문 구동을 의미하지 않습니다. 이동 또는 초기 위치 탐색 중 30초 동안 층 감지가 없으면 정지합니다. 이 교육용 모형의 정지 로직은 인증된 산업용 안전장치가 아닙니다.

## 6. Verification & Results

| 검증 대상 | 결과 | 확인 범위 |
| --- | --- | --- |
| 거리 처리 서비스 | **13/13 PASS** | 원본 `ruler.c` + 모의 HAL·센서 |
| PC UART 프로토콜 | **13/13 PASS** | 원본 `protocol.py`의 프레임 및 응답 해석 |
| 기본 PC 단위 테스트 | **26/26 PASS** | 위 두 테스트 합계 |
| MCU C–Python 프로토콜 호환성 | **21/21 PASS** | 실제 C 파서·remote + Python 프로토콜 / 모의 HAL·센서 |
| Python 문법 검사 | **3/3 PASS** | `compile()` |
| 원본 보존 | **148/148 일치** | 선별 파일 SHA-256 |
| Release 영상 | **SHA-256 일치** | 원본 미디어 기록과 비교 |
| 실물 동작 | 기존 11월 시연 기록 | 재검증 아님 |
| MCU 전체 재빌드 | **PASS — 0 errors, 1 warning** | 12월 15일 GitHub 복제본 (`dc699c0`), ELF 생성 |

PC 테스트에서는 UART 수신 콜백을 호스트에서 호출하며, 실제 MCU 인터럽트 타이밍·전기적 통신·센서·모터·GUI 실행 및 실물 동작을 새로 검증하지 않았습니다.

### STM32CubeIDE 재빌드 · 2026.12.15

GitHub 초기 커밋 `dc699c0`을 별도 검증 작업 공간에 가져와 원본 펌웨어 수정 및 CubeMX 코드 재생성 없이 재빌드했습니다.

| 항목 | 결과 |
| --- | --- |
| Build | 성공 |
| Errors / Warnings | 0 / 1 |
| 빌드 시간 | 5.293초 |
| ELF text | 31,336 bytes |
| ELF data | 164 bytes |
| ELF bss | 2,596 bytes |

`display.c:55`의 문자열 출력 길이 경고 1건은 원본 보존을 위해 수정하지 않았습니다. 빌드 후 Git 상태에서 IDE 설정 파일(`.settings/language.settings.xml`)만 변경되었으며 추적 대상 펌웨어와 Python 소스는 변경되지 않았습니다.

[테스트 코드](tests/) · [실행 로그](docs/results/host-tests.txt) · [검증 범위](docs/results/verification.md)

### 거리 처리 정량 검증 및 UART 전송 시간 분석 · 2026.12.15

| 항목 | 결과 | 검증 범위 |
| --- | --- | --- |
| 거리 변환 | 22,001/22,001 입력 일치 · 최대 절삭 오차 0.999 cm | 가상 ECHO 1,000–23,000 μs, 기존 ruler.c 실행 |
| Median Filter | 6/6 일치 · 평균 절대 오차(MAE) 17.833 → 0.500 cm | 가상 50 cm 기준, 각 창의 마지막 원시값 대비 필터 출력 |
| UART 전송 시간 | 층 호출 0.868 ms · 상태 조회 1.215 ms | 115200 bps, 8N1 기준 요청·응답 직렬화 시간 계산 |

거리 결과는 소프트웨어 정수 연산 및 합성 입력의 필터 효과이며, 실제 센서 정확도가 아닙니다. UART 값은 이론적 전송 시간으로 MCU 처리·큐·USB·OS 지연을 포함하지 않습니다. 기존 26개 PC 단위 테스트와 구분한 추가 분석입니다.

[추가 검증 및 UART 분석](docs/results/quantitative-analysis.md) · [실행 로그](docs/results/quantitative-tests.txt) · [테스트 소스](tests/test_ruler_quantitative.c)

### MCU–PC 프로토콜 호환성 검증 · 2026.12.15

원본 `uart_protocol.c`와 `remote.c`를 PC에서 컴파일하고, 원본 `protocol.py`의 요청 프레임을 수신 콜백에 입력해 C 응답 바이트 및 Python 디코딩 결과를 비교했습니다.

| 확인 항목 | 결과 |
| --- | --- |
| 프레임 분할 및 메인 루프 처리 | 2/2 PASS |
| 층 호출 및 모의 수락·거부 | 4/4 PASS |
| 상태·환경·시간 조회 및 미확인 데이터 | 7/7 PASS |
| 체크섬·길이 오류·복구 및 미지원 명령 | 6/6 PASS |
| 수신 큐 포화 및 복구 | 2/2 PASS |
| **합계** | **21/21 PASS** |

실제 C 로직과 Python 프로토콜의 호환성을 검증했습니다. 층 호출 수락·거부, 센서 값은 모의 서비스로 설정했으므로 실제 운행 FSM 및 물리 통신 시험은 아닙니다. 큐 포화 시 신규 패킷이 폐기되는 동작도 확인했습니다.

[호환성 검증 및 재현 방법](docs/results/uart-compatibility.md) · [실행 로그](docs/results/uart-compatibility-tests.txt) · [테스트 소스](tests/test_uart_compatibility.py)

## 7. Troubleshooting

| 문제 | 원인 및 해결 |
| --- | --- |
| LCD 글자가 섞임 | 여러 서비스가 같은 줄을 직접 변경 → display로 출력 담당 통합 및 줄 캐싱 |
| 이동 중 거리 표시가 멈춤 | 센서 설치 방향과 필터 방향이 반대 → 상승 시 증가, 하강 시 감소를 허용하도록 방향 연동 |

위 내용은 11월 9일 발표자료에 기록된 해결 과정이며 정량 개선율은 측정하지 않았습니다.

## 8. Build & Reproduce

[빌드 및 실행 가이드](docs/build.md)를 참고하세요.

```text
stm32-3floor-elevator/
├── Core/           # Application, Service, Driver, HAL 연동
├── Drivers/        # CMSIS / STM32 HAL
├── pc_app/         # Python GUI 및 UART 프로토콜
├── tests/          # PC 단위 테스트
├── docs/           # 사진, 기술 문서, 검증 로그 및 출처
└── *.ioc / *.ld    # CubeMX 및 링커 설정
```

## 9. Limitations & Next Steps

- 일부 동기식 HAL 호출 및 DHT11 읽기 때문에 실제 모터 스텝 간격이 지연될 수 있습니다.
- UART 수신 링 큐는 4슬롯 중 최대 3패킷을 보관하며, 가득 찰 때 신규 패킷을 폐기합니다.
- 거리 필터링은 표시 안정화를 위한 처리이며 거리 오차, 반복 운행 성공률 및 실제 응답 시간을 정량 검증하지 않았습니다.
- 실물 재검증 및 실제 UART 전기적 연결에서의 왕복 응답 시간 계측은 수행하지 않았습니다. MCU 재빌드에서 확인한 `display.c`의 문자열 출력 길이 경고는 향후 개선 대상으로 남겨 두었습니다.

## 10. Source & Attribution

2인 팀 프로젝트의 보관 소스를 기준으로 정리했습니다. 직접 구현 범위, 팀원 담당 범위 및 기존 라이브러리를 구분합니다. 원본 코드 및 라이선스 표기는 유지했으며 별도의 포괄 라이선스를 부여하지 않습니다. 팀 공동 자료 및 제3자 자료는 공개·재배포 권한 확인이 필요합니다.

[소스 출처 및 검토](docs/source-review.md)
