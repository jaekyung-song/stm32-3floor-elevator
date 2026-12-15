# MCU–PC protocol compatibility

2026-12-15 · Host-only integration verification, additional portfolio review.

The original MCU `uart_protocol.c` and `remote.c` are compiled into a Linux shared library. The original `pc_app/protocol.py` creates the request frames and parses the returned frames. The shim captures the original transmit function's bytes and injects incoming bytes through the original receive-complete callback. HAL calls and downstream elevator/sensor/time services are mocked; the original application source is unchanged.

```mermaid
flowchart LR
    P[Python frame builder] --> H[Mock UART RX]
    H --> C[Original C RX callback and parser]
    C --> Q[Original remote RX queue]
    Q --> R[Original remote task]
    R --> S[Mock elevator and sensors]
    R --> T[Original C response framing]
    T --> X[Mock HAL TX capture]
    X --> D[Python frame parser and decoders]
```

| Verification | Result | Evidence |
| --- | --- | --- |
| Partial frame / deferred dispatch | 2/2 | No response before complete frame and remote task |
| Call request / modeled accept-reject | 4/4 | Floor index conversion, exact replies, missing payload |
| Query and unavailable data | 7/7 | Status, temperature, distance, RTC, unknown values |
| Unknown command / parser error handling | 6/6 | Unknown command, checksum discard, recovery, invalid LEN, error callback, max LEN |
| Queue capacity and recovery | 2/2 | FIFO of 3 packets, fourth discarded, next request after drain |
| **Total** | **21/21 PASS** | Exact bytes and decoded results |

Example: a Python-generated 2F request `AA 02 40 02 44` is dispatched as floor index 1 by the C remote service, then the C response is `AA 02 C0 00 C2` when the mock accepts it. This checks request/response compatibility, not actual arrival.

The queue has four slots and reserves one slot to distinguish full from empty; the fourth pending packet is discarded rather than overwriting an earlier packet. The test confirms this limitation, not a lossless queue. The checksum is a sum modulo 256, not a CRC.

## Reproduce

Linux with GCC and Python 3 (no PySerial or hardware required):

```sh
python -S tests/test_uart_compatibility.py
```

The Python runner builds the shared library in a temporary directory. See [test source](../../tests/test_uart_compatibility.py), [C shim](../../tests/uart_host_shim.c), [output](uart-compatibility-tests.txt) and [protocol definition](../protocol.md).

## Scope

The 21 integration checks are separate from the original 26 host unit checks and the synthetic distance sweep. This exercises C/Python frame compatibility and C queue/dispatch behavior, but not the actual STM32 interrupt timing, electrical link, Tkinter GUI execution, motor or sensor behavior. Modeled accept/reject and invalid-floor tests exercise the interface with a stub, not the actual elevator FSM. No new hardware run or MCU rebuild was performed.
