"""
시리얼 포트 송수신 담당

수신은 별도 스레드에서 계속 읽고, 완성된 프레임을 큐에 넣는다.
GUI(메인 스레드)는 큐만 꺼내서 화면을 갱신한다.

큐에 들어가는 이벤트
  ("frame", cmd, payload, raw)
  ("cksum_err", raw)
  ("error", 메시지)          : 포트 오류 (케이블 분리 등) -> 연결 종료됨
"""

import queue
import threading

import serial
import serial.tools.list_ports

from protocol import FrameParser


def list_ports():
    """[(device, 설명), ...]  예: ("COM5", "STMicroelectronics STLink Virtual COM Port (COM5)")"""
    return [(p.device, p.description) for p in serial.tools.list_ports.comports()]


class SerialWorker:
    def __init__(self):
        self.ser = None
        self.events = queue.Queue()
        self._thread = None
        self._running = False
        self._parser = FrameParser()

    @property
    def is_open(self):
        return self.ser is not None and self.ser.is_open

    def open(self, port, baudrate=115200):
        self.close()
        self.ser = serial.Serial(port, baudrate, timeout=0.05)
        self.ser.reset_input_buffer()
        self._parser.reset()
        self._running = True
        self._thread = threading.Thread(target=self._rx_loop, daemon=True)
        self._thread.start()

    def close(self):
        self._running = False
        if self._thread is not None and self._thread is not threading.current_thread():
            self._thread.join(timeout=0.5)
        self._thread = None
        if self.ser is not None:
            try:
                self.ser.close()
            except Exception:
                pass
        self.ser = None

    def send(self, frame):
        if not self.is_open:
            raise IOError("포트가 열려 있지 않습니다")
        self.ser.write(frame)

    def _rx_loop(self):
        while self._running:
            try:
                data = self.ser.read(self.ser.in_waiting or 1)
            except Exception as e:
                if self._running:
                    self._running = False
                    self.events.put(("error", str(e)))
                break
            if data:
                for ev in self._parser.feed(data):
                    self.events.put(ev)
