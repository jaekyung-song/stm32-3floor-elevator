# UART protocol

Source: `Core/Src/driver/uart_protocol/uart_protocol.c`, `Core/Src/ap/service/remote/remote.c`, `pc_app/protocol.py`.

Frame: `AA | LEN | CMD | Payload | CKSUM`. LEN includes CMD; accepted range 1–15, max 14 payload bytes. Checksum is the low 8 bits of LEN, CMD and payload sum. Response CMD = request CMD OR `0x80`.

| Request | CMD | Payload | Response | Response payload |
| --- | --- | --- | --- | --- |
| Temperature/humidity | 0x20 | none | 0xA0 | temperature integer, decimal, humidity integer, 0; error 0x01 if invalid |
| Distance | 0x30 | none | 0xB0 | distance high, low |
| Floor call | 0x40 | floor 1–3 | 0xC0 | 0x00 accept / 0x01 reject |
| Elevator status | 0x41 | none | 0xC1 | floor, direction, state, request bits, distance high, low |
| RTC | 0x50 | none | 0xD0 | year, month, date, weekday, hour, minute, second |

Floor 0 means unknown. Distance 0xFFFF means unavailable. Direction 0/1/2 = stop/up/down; state 0/1/2/3 = idle/moving/door/homing. DOOR here is an arrival dwell state, not a claim of a physical door actuator. Call 2F example: `AA 02 40 02 44`.

Legacy LED command macros remain in the header but are not implemented by `remote_handle()` for this project. Unknown requests receive an error response. Incoming receive checksum errors are discarded in firmware. Checksum is not a CRC.
