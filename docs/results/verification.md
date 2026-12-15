# Verification record

- 2026-11: Existing presentation and demonstration evidence. No new hardware operation is claimed.
- 2026-12-15: Prepared repository candidate; reran the two host harnesses (26/26 PASS), checked Python syntax (3/3), compared 148 selected original files byte-for-byte and recorded SHA-256.
- STM32CubeIDE clean build: not performed.
- Hardware retest: not performed.

The C harness uses the original `ruler.c`, mock HAL and HC-SR04 functions. The Python harness exercises `protocol.py`; it does not verify the MCU packet parser, serial driver, GUI behavior, or end-to-end communications.

The prior November presentation describes seven floor-request scenarios as PC-simulated. The original simulator or its execution log is not included in the selected project archive; those scenarios are not counted as new verified tests.

See [host test log](host-tests.txt) and [source hashes](source-sha256.txt). The original archive and media provenance are described in [source review](../source-review.md).
