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
