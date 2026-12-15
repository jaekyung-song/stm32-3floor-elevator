"""Run the original MCU UART parser + remote service against original Python protocol.
No STM32 hardware or serial port required. Linux/GCC shared library.
"""
import ctypes as C
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "pc_app"))
import protocol as P

def main():
    with tempfile.TemporaryDirectory() as tmp:
        lib = Path(tmp) / "uart_host.so"
        subprocess.run(["gcc", "-std=c11", "-shared", "-fPIC", "-I.",
                        "-Itests/uart_stubs", "tests/uart_host_shim.c",
                        "-o", str(lib)], cwd=ROOT, check=True)
        h = C.CDLL(str(lib))
        h.host_feed.argtypes = [C.c_uint8]
        h.host_tx_size.restype = C.c_uint
        h.host_tx_byte.argtypes = [C.c_uint]
        h.host_tx_byte.restype = C.c_uint
        results = []
        def check(name, condition):
            results.append(bool(condition))
            print(("PASS " if condition else "FAIL ") + name)
        def feed(data):
            for b in data:
                h.host_feed(b)
        def captured():
            return bytes(h.host_tx_byte(i) for i in range(h.host_tx_size()))
        def events():
            return P.FrameParser().feed(captured())
        def req(cmd, payload=b""):
            feed(P.build_frame(cmd, payload))
            h.host_run()
            return events()
        def exact(cmd, payload):
            return captured() == P.build_frame(cmd, payload)

        h.host_reset()
        frame = P.build_frame(P.CMD_ELEV_CALL, b"\x02")
        feed(frame[:2]); h.host_run()
        check("partial request: no response", not captured())
        feed(frame[2:])
        check("ISR queues; no reply before remote task", not captured() and h.host_requested_floor()==-99)
        h.host_run()
        check("2F call: zero-based dispatch and exact response", h.host_requested_floor()==1 and exact(0xc0,b"\x00"))
        h.host_reset(); h.host_accept(0); req(0x40,b"\x02")
        check("rejected call response", exact(0xc0,b"\x01"))
        h.host_reset(); req(0x40,b"\x04")
        check("invalid floor rejected", exact(0xc0,b"\x01"))
        h.host_reset(); req(0x40)
        check("missing floor payload rejected", exact(0xc0,b"\x01") and h.host_requested_floor()==-99)
        h.host_reset(); e=req(0x41)
        check("status exact frame and Python decode", exact(0xc1,bytes([2,1,1,5,0,25])) and P.parse_elev_status(e[0][2])==dict(floor=2,dir=1,state=1,requests=[True,False,True],distance=25))
        h.host_reset(); e=req(0x20)
        check("temperature exact frame and decode", exact(0xa0,bytes([24,5,19,0])) and P.parse_temp_humid(e[0][2])==("24.5","19"))
        h.host_reset(); e=req(0x30)
        check("distance exact frame and decode", exact(0xb0,bytes([0,25])) and P.parse_distance(e[0][2])==25)
        h.host_reset(); e=req(0x50)
        check("RTC exact frame and decode", exact(0xd0,bytes([26,11,6,6,0,10,29])) and P.parse_time(e[0][2])==("2026-11-06 [FRI]","12:10:29 am"))
        h.host_reset(); h.host_unknown(); e=req(0x41)
        check("unknown floor/distance status", exact(0xc1,bytes([0,1,1,5,255,255])) and P.parse_elev_status(e[0][2])["floor"] is None and P.parse_elev_status(e[0][2])["distance"] is None)
        h.host_reset(); h.host_unknown(); e=req(0x30)
        check("unknown distance response", exact(0xb0,b"\xff\xff") and P.parse_distance(e[0][2]) is None)
        h.host_reset(); h.host_unknown(); e=req(0x20)
        check("invalid temperature response", exact(0xa0,b"\x01") and P.parse_temp_humid(e[0][2]) is None)
        h.host_reset(); req(0x60)
        check("unknown command error", exact(0xe0,b"\x01"))
        h.host_reset(); feed(frame[:-1]+bytes([frame[-1]^1])); h.host_run()
        check("bad checksum discarded", not captured() and h.host_requested_floor()==-99)
        req(0x40,b"\x02")
        check("valid frame after checksum failure", exact(0xc0,b"\x00"))
        h.host_reset(); feed(b"\x99\xaa\x00\xaa\x10"); req(0x30)
        check("noise and invalid length recovery", exact(0xb0,b"\x00\x19"))
        h.host_reset(); feed(frame[:3]); h.host_error(); req(0x30)
        check("UART error callback resets parser", exact(0xb0,b"\x00\x19"))
        h.host_reset(); req(0x60,bytes(range(14)))
        check("maximum valid LEN 15", exact(0xe0,b"\x01"))
        h.host_reset()
        feed(P.build_frame(0x30)+P.build_frame(0x41)+P.build_frame(0x20)+P.build_frame(0x50))
        h.host_run()
        check("queue FIFO: first three retained, fourth dropped", [e[1] for e in events()]==[0xb0,0xc1,0xa0] and all(e[0]=="frame" for e in events()))
        req(0x50)
        check("queue recovers after drain", [e[1] for e in events()]==[0xb0,0xc1,0xa0,0xd0])
        print(f"{sum(results)}/{len(results)} PASS")
        return 0 if all(results) else 1

if __name__ == "__main__":
    sys.exit(main())
