# Verification record

- 2026-11: Existing presentation and demonstration evidence. No new hardware operation is claimed.
- 2026-12-15: Prepared repository candidate; reran the two host harnesses (26/26 PASS), checked Python syntax (3/3), compared 148 selected original files byte-for-byte and recorded SHA-256.
- 2026-12-15: STM32CubeIDE rebuild of a fresh GitHub clone (`dc699c0`): **PASS — 0 errors, 1 warning**. See the rebuild record below.
- Hardware retest: not performed.

The initial C harness uses original `ruler.c` with mocked HAL and HC-SR04. The initial Python harness tests `protocol.py` only. The supplementary integration harness below separately exercises the original MCU packet parser, UART callbacks, remote service and Python protocol with mocked hardware.

The prior November presentation describes seven floor-request scenarios as PC-simulated. The original simulator or its execution log is not included in the selected project archive; those scenarios are not counted as new verified tests.

See [host test log](host-tests.txt) and [source hashes](source-sha256.txt). The original archive and media provenance are described in [source review](../source-review.md).

## STM32CubeIDE rebuild — 2026-12-15

The project was imported from a fresh clone of `main` at initial commit `dc699c0`, without copying into the workspace or regenerating CubeMX code. The user-provided IDE console screenshot confirms the build and ELF output. The preceding Clean operation is not independently visible in the screenshot.

| Item | Result |
| --- | --- |
| Build | PASS (0 errors, 1 warning) |
| Output | `20261105_elevator.elf` |
| Build time | 5.293 s |
| text / data / bss | 31,336 / 164 / 2,596 bytes |
| Post-build Git status | Only `.settings/language.settings.xml` modified; no tracked application, driver, or Python source changes reported |

The compiler reported a possible formatted-output truncation at `display.c:55` (`snprintf(floor_str, sizeof(floor_str), "%dF", floor + 1)`). `floor_str` has four bytes; expected floor labels `1F`–`3F` fit, but the compiler cannot establish that range from the `int` return value. The original firmware was not edited or the warning suppressed. This is a build verification, not a hardware retest or a proof of runtime correctness.

## Supplementary host verification — 2026-12-15

Executed 22,001 synthetic ECHO-duration input cases and six synthetic median-filter windows using original `ruler.c`; all expected values matched. Existing 26 host cases also passed on rerun. UART wire-time calculations are theoretical, not a latency measurement. See [analysis](quantitative-analysis.md) and [actual output](quantitative-tests.txt). No new hardware test or MCU rebuild was performed for this supplementary host test addition.

## MCU–PC protocol compatibility — 2026-12-15

21/21 host integration checks passed using original C UART parser and remote service with original Python frame builder/parser. Mocked HAL and downstream services provide synthetic inputs. The initial 26 host unit checks and the supplemental distance tests also passed on rerun. See [scope and reproduction](uart-compatibility.md) and [actual output](uart-compatibility-tests.txt). This does not measure physical UART timing, real sensor or elevator FSM operation, or GUI behavior. No new MCU build or hardware run was performed.
