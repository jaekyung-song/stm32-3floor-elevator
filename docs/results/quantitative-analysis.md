# Quantitative supplementary verification

2026-12-15 · PC-only tests and theoretical UART analysis. Original MCU and PC application source files are unchanged.

## 1. Distance conversion

The actual `ruler_task()` in `ruler.c` was executed with mocked HAL and HC-SR04 functions. Each independent synthetic window provides one valid ECHO duration from 1,000 to 23,000 μs (1 μs increments, 22,001 input cases). The reference is the unrounded distance using the same assumed sound speed of 340 m/s, i.e. duration × 0.017 cm. This measures integer truncation, not physical sensor accuracy.

| Metric | Result |
| --- | --- |
| Expected integer output | 22,001/22,001 match |
| Mean absolute truncation error | 0.499477 cm |
| Maximum truncation error | 0.999 cm |

## 2. Median filter

Six manually constructed three-sample windows use a constant reference of 50 cm with direction restriction disabled. The last raw sample in each window is compared with the actual filter output for that window, using mean absolute error (MAE).

| Samples (cm) | Last raw sample (cm) | Filter output (cm) |
| --- | ---: | ---: |
| 50, 50, 110 | 110 | 50 |
| 2, 50, 50 | 50 | 50 |
| 49, 50, 51 | 51 | 50 |
| 48, 51, 95 | 95 | 51 |
| 50, 20, 49 | 49 | 49 |
| 51, 51, 50 | 50 | 51 |

All 6 expected filter outputs matched. Last-sample MAE: 17.833 cm; filtered MAE: 0.500 cm. These are illustrative synthetic cases, not a representative sensor dataset or a measured physical accuracy improvement. The original 13 distance and 13 Python protocol cases also passed on rerun.

## 3. UART theoretical wire time

USART2: 115200 bps, 8N1 (10 bits per byte). Each frame has four overhead bytes (SOF, LEN, CMD, CKSUM) plus payload. Request plus successful response serialization time = total bytes × 10 / 115200 s.

| Command | Request bytes | Response bytes | Total wire time (ms) |
| --- | ---: | ---: | ---: |
| Floor call (0x40) | 5 | 5 | 0.868 |
| Status (0x41) | 4 | 10 | 1.215 |
| Temperature/humidity (0x20) | 4 | 8 | 1.042 |
| Distance (0x30) | 4 | 6 | 0.868 |
| RTC (0x50) | 4 | 11 | 1.302 |

These are ideal serialization times, not measured round-trip latencies. MCU service scheduling, interrupt masking, queueing, USB-to-UART, OS and GUI delays are excluded. The 500 ms GUI timeout is a configuration value, not a guarantee of latency.

## 4. Reproduce

From repository root on Linux/GCC:

```sh
gcc -std=c11 -I. -Itests/stubs tests/test_ruler_quantitative.c -o /tmp/ruler_quantitative
/tmp/ruler_quantitative
```

See [actual output](quantitative-tests.txt), [test source](../../tests/test_ruler_quantitative.c), [UART protocol](../protocol.md), and [original verification](verification.md).

No physical sensor measurement, end-to-end UART latency measurement, Python speed benchmark or new hardware run was performed.
