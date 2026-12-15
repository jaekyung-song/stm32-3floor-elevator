"""
STM32 엘리베이터 UART 프로토콜 (Core/Src/ap/service/remote 기준)

프레임: SOF(0xAA) | LEN | CMD | Payload(N) | CKSUM
  LEN   = CMD + Payload 바이트 수 (1 + N)
  CKSUM = (LEN + CMD + Payload 합) & 0xFF
응답 CMD = 요청 CMD + 0x80
"""

PKT_START = 0xAA
PKT_MAX_LEN = 16          # 펌웨어와 동일: LEN 이 0 이거나 16 이상이면 버림

# 요청 CMD (PC -> STM32)
CMD_TEMP_HUMID_REQ = 0x20
CMD_DISTANCE_REQ = 0x30
CMD_ELEV_CALL = 0x40          # payload [층 1~3]
CMD_ELEV_STATUS_REQ = 0x41
CMD_TIME_REQ = 0x50

# 응답 CMD (STM32 -> PC)
RSP_FLAG = 0x80
CMD_TEMP_HUMID_RSP = 0xA0
CMD_DISTANCE_RSP = 0xB0
CMD_ELEV_CALL_RSP = 0xC0
CMD_ELEV_STATUS_RSP = 0xC1
CMD_TIME_RSP = 0xD0

RSP_OK = 0x00
RSP_ERR = 0x01

DIST_NONE = 0xFFFF

FLOOR_COUNT = 3

DIR_STOP, DIR_UP, DIR_DOWN = 0, 1, 2
DIR_TEXT = {DIR_STOP: "정지", DIR_UP: "▲ 상승", DIR_DOWN: "▼ 하강"}

STATE_IDLE, STATE_MOVING, STATE_DOOR, STATE_HOMING = 0, 1, 2, 3
STATE_TEXT = {
    STATE_IDLE: "대기",
    STATE_MOVING: "이동 중",
    STATE_DOOR: "도착 (문 열림)",
    STATE_HOMING: "위치 찾는 중",
}

DAY_TEXT = ("SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT")


def response_cmd(req_cmd):
    """요청 CMD 에 대한 응답 CMD"""
    return (req_cmd + RSP_FLAG) & 0xFF


def checksum(length, cmd, payload):
    return (length + cmd + sum(payload)) & 0xFF


def build_frame(cmd, payload=b""):
    """요청 프레임 생성 -> bytes"""
    payload = bytes(payload)
    length = 1 + len(payload)
    if length >= PKT_MAX_LEN:
        raise ValueError("payload 가 너무 깁니다")
    cksum = checksum(length, cmd, payload)
    return bytes([PKT_START, length, cmd]) + payload + bytes([cksum])


def to_hex(data):
    """b'\\xaa\\x02' -> 'AA 02'"""
    return " ".join("{:02X}".format(b) for b in data)


class FrameParser:
    """펌웨어와 같은 4단계 FSM (START -> LEN -> DATA -> CHK)

    feed() 에 받은 바이트를 넣으면 완성된 이벤트 리스트를 돌려줌
      ("frame", cmd, payload, raw)   : 체크섬 정상
      ("cksum_err", raw)             : 체크섬 오류
    """

    WAIT_START, WAIT_LEN, WAIT_DATA, WAIT_CHK = range(4)

    def __init__(self):
        self.reset()

    def reset(self):
        self.state = self.WAIT_START
        self.length = 0
        self.buf = bytearray()

    def feed(self, data):
        events = []
        for b in data:
            ev = self._feed_byte(b)
            if ev is not None:
                events.append(ev)
        return events

    def _feed_byte(self, b):
        if self.state == self.WAIT_START:
            if b == PKT_START:
                self.state = self.WAIT_LEN

        elif self.state == self.WAIT_LEN:
            if b == 0 or b >= PKT_MAX_LEN:
                self.reset()
            else:
                self.length = b
                self.buf = bytearray()
                self.state = self.WAIT_DATA

        elif self.state == self.WAIT_DATA:
            self.buf.append(b)
            if len(self.buf) >= self.length:
                self.state = self.WAIT_CHK

        elif self.state == self.WAIT_CHK:
            raw = bytes([PKT_START, self.length]) + bytes(self.buf) + bytes([b])
            cmd = self.buf[0]
            payload = bytes(self.buf[1:])
            ok = checksum(self.length, cmd, payload) == b
            self.reset()
            if ok:
                return ("frame", cmd, payload, raw)
            return ("cksum_err", raw)

        return None


# ---------- 응답 Payload 해석 ----------

def parse_elev_status(payload):
    """[층, 방향, 상태, 요청bit, 거리hi, 거리lo] -> dict"""
    if len(payload) < 6:
        raise ValueError("엘리베이터 상태 payload 길이 오류")
    floor = payload[0] if 1 <= payload[0] <= FLOOR_COUNT else None
    dist = (payload[4] << 8) | payload[5]
    return {
        "floor": floor,                                   # 1~3, 모르면 None
        "dir": payload[1],
        "state": payload[2],
        "requests": [bool(payload[3] & (1 << i)) for i in range(FLOOR_COUNT)],
        "distance": None if dist == DIST_NONE else dist,  # cm
    }


def parse_temp_humid(payload):
    """[온도 정수, 온도 소수, 습도 정수, 습도 소수] -> (온도, 습도) 문자열, 값 없으면 None"""
    if len(payload) < 4:
        return None
    temp = "{}.{}".format(payload[0], payload[1])
    humid = "{}".format(payload[2])
    return temp, humid


def parse_distance(payload):
    """[상위, 하위] (빅엔디안) -> cm, 없으면 None"""
    if len(payload) < 2:
        raise ValueError("거리 payload 길이 오류")
    dist = (payload[0] << 8) | payload[1]
    return None if dist == DIST_NONE else dist


def parse_time(payload):
    """[yy, mm, dd, 요일, hh, mi, ss] -> ("2026-11-06 [FRI]", "11:41:23 am")"""
    if len(payload) < 7:
        raise ValueError("시간 payload 길이 오류")
    yy, mm, dd, day, hh, mi, ss = payload[:7]
    day_s = DAY_TEXT[day - 1] if 1 <= day <= 7 else "---"
    h12 = hh % 12 or 12
    ampm = "am" if hh < 12 else "pm"
    return ("20{:02d}-{:02d}-{:02d} [{}]".format(yy, mm, dd, day_s),
            "{:02d}:{:02d}:{:02d} {}".format(h12, mi, ss, ampm))
