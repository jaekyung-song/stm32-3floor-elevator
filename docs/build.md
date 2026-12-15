# Build & Reproduce

## 1. STM32CubeIDE

- STM32F411RET6 (NUCLEO-F411RE), STM32CubeMX 6.18.1, STM32Cube FW_F4 V1.28.3.
- STM32CubeIDE에서 원본 프로젝트의 이름 `20261105_elevator`를 유지합니다.
- 별도 workspace를 사용합니다. 원본 실습 프로젝트와 중복 import하지 않습니다.

1. ZIP 압축을 풀고 `stm32-3floor-elevator` 폴더를 확인합니다.
2. STM32CubeIDE의 File → Import → General → Existing Projects into Workspace를 선택합니다.
3. Select root directory로 해당 폴더를 지정합니다. `.project`가 있는 폴더입니다.
4. `20261105_elevator`를 선택하고 Finish. 필요 시 Debug 빌드 구성을 활성화합니다.
5. 프로젝트 우클릭 → Clean Project, 이어 Build Project. 또는 Project → Clean 후 Build.
6. Console의 `arm-none-eabi-size` 출력, `Build Finished`, 오류·경고 개수와 ELF 생성 여부를 확인합니다.

CubeMX 코드 재생성 및 자동 마이그레이션은 하지 않습니다. 도구 호환성 문제가 있으면 원본을 수정하기 전에 기록합니다. 기존 `Debug` 결과물은 배제되어 있으며 새 빌드 결과가 필요합니다.

## 2. Pin mapping

| 기능 | 핀 | 비고 |
| --- | --- | --- |
| 층 센서 1/2/3 | PC12 / PC11 / PC10 | 상승 에지 EXTI |
| 버튼 1/2/3 | PC0 / PC1 / PC3 | GPIO 입력 |
| 층 LED 1/2/3 | PB13 / PB14 / PB15 | GPIO |
| 스텝모터 IN1–IN4 | PA0 / PA1 / PA4 / PB0 | GPIO |
| 초음파 | PC5 Trig / PC6 Echo | EXTI 양 에지, TIM10 |
| DHT11 | PC8 | GPIO |
| LCD / RTC | PB8 SCL / PB9 SDA | I2C1 100 kHz |
| 부저 | PA11 | TIM1 CH4 |
| PC UART | PA2 TX / PA3 RX | USART2 115200, 8N1 |

PC4는 GPIO 출력으로 설정되어 있지만 발표자료의 기능 매핑에는 포함되지 않습니다. 실제 연결·전압·공통 GND는 실물 제작 당시 조건에 맞춰 확인해야 합니다.

## 3. PC GUI

Python 3, Tkinter, PySerial 필요. GUI는 실제 보드 연결 없이 전체 운행 상태를 검증할 수 없습니다.

```sh
python -m pip install -r pc_app/requirements.txt
python pc_app/main.py
```

ST-LINK VCP의 COM 포트와 115200 bps를 선택합니다. 연결 후 층 호출 및 상태 조회 기능을 사용할 수 있습니다. 실제 보드 연결·동작 검증은 별도입니다.

## 4. Host tests

```sh
gcc -std=c11 -I. -Itests/stubs tests/test_ruler.c -o /tmp/elevator_ruler_review
/tmp/elevator_ruler_review
python tests/test_protocol.py
```

Linux/GCC 예시입니다. Windows에서 GCC를 사용하는 경우 실행 파일 경로를 환경에 맞게 지정합니다. MCU 재빌드와 별개입니다.

### Supplementary tests (Linux/GCC)

```sh
gcc -std=c11 -I. -Itests/stubs tests/test_ruler_quantitative.c -o /tmp/ruler_quantitative
/tmp/ruler_quantitative
python -S tests/test_uart_compatibility.py
```

The UART test builds a temporary Linux shared library from original C sources and uses Python's standard-library ctypes. No physical board or serial port is required. See [distance analysis](results/quantitative-analysis.md) and [UART compatibility](results/uart-compatibility.md). These are PC verification steps, not MCU rebuild instructions.
