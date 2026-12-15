"""Host-only checks of original PC protocol.py; no serial device needed."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pc_app"))
import protocol as P
results = {}
def check(name, cond):
    results[name] = bool(cond)
f = P.build_frame(0x40, b'\x02')
check('call frame exact bytes', f == bytes.fromhex('AA 02 40 02 44'))
check('empty request', P.build_frame(0x41) == bytes.fromhex('AA 01 41 42'))
parser = P.FrameParser()
check('fragmented frame', parser.feed(f[:2]) == [] and parser.feed(f[2:]) == [('frame', 0x40, b'\x02', f)])
check('concatenated frames', len(P.FrameParser().feed(f+f)) == 2)
check('checksum rejection', P.FrameParser().feed(f[:-1]+b'\x00')[0][0] == 'cksum_err')
check('noise and invalid length recovery', P.FrameParser().feed(b'\x01\xaa\x00\xaa\x10'+f) == [('frame', 0x40, b'\x02', f)])
try:
    P.build_frame(0x40, bytes(15))
    ok = False
except ValueError:
    ok = True
check('oversized payload rejection', ok)
check('maximum accepted frame', len(P.FrameParser().feed(P.build_frame(0x40, bytes(14)))) == 1)
check('status decoding', P.parse_elev_status(bytes([2,1,1,5,0,25])) == dict(floor=2,dir=1,state=1,requests=[True,False,True],distance=25))
check('unknown floor and distance', P.parse_elev_status(bytes([0,0,0,0,255,255]))['floor'] is None and P.parse_distance(b'\xff\xff') is None)
check('distance big endian', P.parse_distance(b'\x01\x02') == 258)
check('temperature and error', P.parse_temp_humid(bytes([24,5,19,0])) == ('24.5','19') and P.parse_temp_humid(b'\x01') is None)
check('RTC formatting', P.parse_time(bytes([26,11,6,6,0,10,29])) == ('2026-11-06 [FRI]','12:10:29 am'))
for name, result in results.items():
    print(('PASS ' if result else 'FAIL ') + name)
print(f'{sum(results.values())}/{len(results)}')
sys.exit(0 if all(results.values()) else 1)
