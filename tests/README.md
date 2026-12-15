# Host verification (portfolio review)
Place `tests/` next to the original `Core/` and `pc_app/` directories.
From the original project root:
```sh
gcc -std=c11 -I. -Itests/stubs tests/test_ruler.c -o /tmp/elevator_ruler_review
/tmp/elevator_ruler_review
python tests/test_protocol.py
```
The C harness includes the original ruler.c without editing it; HAL and HC-SR04 are stubbed, and both internal filtering and public task logic are exercised.
The Python harness imports the original protocol.py. It does not exercise serial hardware, the GUI, the STM32 UART ISR, or the actual sensor/motor.
These are new portfolio-review tests, not original 2026 November project tests.

## Supplementary host verification

```sh
gcc -std=c11 -I. -Itests/stubs tests/test_ruler_quantitative.c -o /tmp/ruler_quantitative
/tmp/ruler_quantitative
python -S tests/test_uart_compatibility.py
```

The quantitative test executes the original distance conversion and filter with synthetic inputs. The UART integration runner compiles the original UART parser and remote service into a temporary Linux shared library (GCC), injects Python frames, captures C responses and checks Python decoding. Separate HAL stubs and mocked downstream services do not alter production code. Hardware timing, actual elevator FSM operation and GUI execution are excluded. Results are in [docs/results](../docs/results/).
