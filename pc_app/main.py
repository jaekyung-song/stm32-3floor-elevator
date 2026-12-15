"""
STM32 Nucleo-F411 엘리베이터 모니터 / 제어 프로그램 (Tkinter)

실행: python main.py
필요: pip install pyserial

- 층 호출 버튼 (1F / 2F / 3F)        -> CMD 0x40
- 엘리베이터 상태 자동 조회 (0.2초)   -> CMD 0x41  (현재 층, 방향, 상태, 요청 층, 거리)
- 온습도 / RTC 시간 자동 조회 (1초)  -> CMD 0x20 / 0x50
"""

import collections
import queue
import time
import tkinter as tk
from tkinter import ttk, messagebox
from tkinter.scrolledtext import ScrolledText

import serial

import protocol as P
from serial_worker import SerialWorker, list_ports

BAUDRATES = ("9600", "19200", "38400", "57600", "115200")
DEFAULT_BAUD = "115200"
RESPONSE_TIMEOUT_MS = 500
POLL_MS = 20                 # 수신 큐 확인 주기
STATUS_PERIOD_MS = 200       # 엘리베이터 상태 조회 주기
SENSOR_PERIOD_MS = 1000      # 온습도 / 시간 조회 주기

# 승강로 그림
SHAFT_W, SHAFT_H = 230, 360
SHAFT_X0, SHAFT_X1 = 70, 170          # 승강로 좌우
FLOOR_TOP_Y, FLOOR_BOTTOM_Y = 80, 345 # 3층 / 1층 바닥 y
CAR_H = 60

COLOR_CAR = "#3b82f6"
COLOR_CAR_DOOR = "#22c55e"
COLOR_CAR_UNKNOWN = "#9ca3af"
COLOR_LAMP_ON = "#facc15"
COLOR_LAMP_OFF = "#e5e7eb"

POLL_CMDS = (P.CMD_ELEV_STATUS_REQ, P.CMD_TEMP_HUMID_REQ, P.CMD_TIME_REQ)


class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("STM32 엘리베이터")
        self.minsize(820, 660)

        self.worker = SerialWorker()
        # 응답 대기 목록: {응답 CMD: deque[(after_id, 요청 CMD, info)]}
        self.pending = collections.defaultdict(collections.deque)
        self.port_map = {}
        self.control_widgets = []

        self.status = None          # 마지막 엘리베이터 상태 dict
        self.poll_ids = []          # 자동 조회 after id

        self._build_ui()
        self.refresh_ports()
        self._set_connected(False)
        self.draw_shaft()

        self.protocol("WM_DELETE_WINDOW", self.on_close)
        self.after(POLL_MS, self.poll_events)

    # ------------------------------------------------------------------
    # 화면 구성
    # ------------------------------------------------------------------
    def _build_ui(self):
        pad = {"padx": 6, "pady": 4}

        # 1. 연결
        conn = ttk.LabelFrame(self, text="연결")
        conn.pack(fill="x", **pad)

        ttk.Label(conn, text="포트").grid(row=0, column=0, **pad)
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(conn, textvariable=self.port_var,
                                       state="readonly", width=40)
        self.port_combo.grid(row=0, column=1, sticky="we", **pad)
        self.refresh_btn = ttk.Button(conn, text="새로고침", command=self.refresh_ports)
        self.refresh_btn.grid(row=0, column=2, **pad)

        ttk.Label(conn, text="보드레이트").grid(row=1, column=0, **pad)
        self.baud_var = tk.StringVar(value=DEFAULT_BAUD)
        self.baud_combo = ttk.Combobox(conn, textvariable=self.baud_var,
                                       values=BAUDRATES, state="readonly", width=10)
        self.baud_combo.grid(row=1, column=1, sticky="w", **pad)

        self.connect_btn = ttk.Button(conn, text="연결", command=self.toggle_connect)
        self.connect_btn.grid(row=1, column=2, **pad)

        self.conn_var = tk.StringVar()
        self.conn_label = ttk.Label(conn, textvariable=self.conn_var)
        self.conn_label.grid(row=0, column=3, rowspan=2, **pad)
        conn.columnconfigure(1, weight=1)

        # 2. 가운데 : 승강로 / 호출 버튼 / 정보
        mid = ttk.Frame(self)
        mid.pack(fill="x", **pad)

        # 2-1. 승강로 그림
        shaft_f = ttk.LabelFrame(mid, text="엘리베이터")
        shaft_f.pack(side="left", fill="y", padx=(0, 6))
        self.canvas = tk.Canvas(shaft_f, width=SHAFT_W, height=SHAFT_H,
                                bg="white", highlightthickness=0)
        self.canvas.pack(padx=4, pady=4)

        # 2-2. 층 호출 버튼 (위에서부터 3F, 2F, 1F)
        call_f = ttk.LabelFrame(mid, text="층 호출")
        call_f.pack(side="left", fill="y", padx=(0, 6))
        self.call_btns = {}
        self.call_lamps = {}
        for row, floor in enumerate(range(P.FLOOR_COUNT, 0, -1)):
            lamp = tk.Canvas(call_f, width=22, height=22, highlightthickness=0)
            item = lamp.create_oval(3, 3, 19, 19, fill=COLOR_LAMP_OFF, outline="#666")
            lamp.grid(row=row, column=0, padx=(8, 2), pady=16)
            self.call_lamps[floor] = (lamp, item)

            btn = tk.Button(call_f, text="{}F".format(floor), width=6, height=2,
                            font=("Segoe UI", 14, "bold"),
                            command=lambda f=floor: self.call_floor(f))
            btn.grid(row=row, column=1, padx=(2, 10), pady=16)
            self.call_btns[floor] = btn
            self.control_widgets.append(btn)

        # 2-3. 정보
        info_f = ttk.LabelFrame(mid, text="상태")
        info_f.pack(side="left", fill="both", expand=True)

        self.floor_var = tk.StringVar(value="--")
        tk.Label(info_f, textvariable=self.floor_var,
                 font=("Segoe UI", 40, "bold"), fg="#111").grid(row=0, column=0, columnspan=2, pady=(6, 0))

        self.state_var = tk.StringVar(value="-")
        self.dir_var = tk.StringVar(value="-")
        self.dist_var = tk.StringVar(value="- cm")
        self.temp_var = tk.StringVar(value="- ℃ / - %")
        self.date_var = tk.StringVar(value="-")
        self.time_var = tk.StringVar(value="-")
        self.link_var = tk.StringVar(value="-")

        rows = (("상태", self.state_var), ("방향", self.dir_var),
                ("거리", self.dist_var), ("온습도", self.temp_var),
                ("날짜", self.date_var), ("시간", self.time_var),
                ("응답", self.link_var))
        for i, (name, var) in enumerate(rows, start=1):
            ttk.Label(info_f, text=name, foreground="#666").grid(row=i, column=0, sticky="w", padx=10, pady=3)
            ttk.Label(info_f, textvariable=var, font=("Segoe UI", 11)).grid(row=i, column=1, sticky="w", padx=6, pady=3)
        info_f.columnconfigure(1, weight=1)

        # 3. 로그
        logf = ttk.LabelFrame(self, text="로그")
        logf.pack(fill="both", expand=True, **pad)

        bottom = ttk.Frame(logf)
        bottom.pack(side="bottom", fill="x", padx=4, pady=(0, 4))
        self.auto_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(bottom, text="자동 조회", variable=self.auto_var,
                        command=self._restart_polling).pack(side="left")
        self.poll_log_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bottom, text="자동 조회 TX/RX 로그 표시",
                        variable=self.poll_log_var).pack(side="left", padx=12)
        ttk.Button(bottom, text="로그 지우기", command=self.clear_log).pack(side="right")

        self.log_text = ScrolledText(logf, height=8, state="disabled",
                                     font=("Consolas", 10))
        self.log_text.pack(fill="both", expand=True, padx=4, pady=4)
        self.log_text.tag_config("tx", foreground="#0066cc")
        self.log_text.tag_config("rx", foreground="#008800")
        self.log_text.tag_config("err", foreground="#cc0000")
        self.log_text.tag_config("info", foreground="#666666")

    # ------------------------------------------------------------------
    # 승강로 그림
    # ------------------------------------------------------------------
    @staticmethod
    def floor_y(floor):
        """층(1~3) 바닥의 y 좌표"""
        step = (FLOOR_BOTTOM_Y - FLOOR_TOP_Y) / (P.FLOOR_COUNT - 1)
        return FLOOR_BOTTOM_Y - (floor - 1) * step

    def draw_shaft(self):
        c = self.canvas
        c.delete("all")
        st = self.status

        # 승강로 벽
        c.create_rectangle(SHAFT_X0, FLOOR_TOP_Y - CAR_H - 10, SHAFT_X1, FLOOR_BOTTOM_Y + 6,
                           outline="#999", width=2, fill="#f8fafc")

        # 층 바닥선, 층 이름, 요청 램프
        for f in range(1, P.FLOOR_COUNT + 1):
            y = self.floor_y(f)
            c.create_line(SHAFT_X0 - 50, y, SHAFT_X1 + 10, y, fill="#bbb")
            c.create_text(SHAFT_X0 - 30, y - CAR_H / 2, text="{}F".format(f),
                          font=("Segoe UI", 14, "bold"), fill="#333")
            on = bool(st and st["requests"][f - 1])
            c.create_oval(SHAFT_X1 + 14, y - CAR_H / 2 - 8, SHAFT_X1 + 30, y - CAR_H / 2 + 8,
                          fill=COLOR_LAMP_ON if on else COLOR_LAMP_OFF, outline="#666")

        # 카(엘리베이터)
        if st is None or st["floor"] is None:
            y = (FLOOR_TOP_Y + FLOOR_BOTTOM_Y) / 2
            color, label = COLOR_CAR_UNKNOWN, "?"
            if st is not None and st["state"] == P.STATE_HOMING:
                label = "▼"
        else:
            y = self.floor_y(st["floor"])
            moving = st["state"] in (P.STATE_MOVING, P.STATE_HOMING)
            # 이동 중이면 마지막으로 지난 층과 다음 층 사이에 그림
            if moving and st["dir"] == P.DIR_UP and st["floor"] < P.FLOOR_COUNT:
                y = (y + self.floor_y(st["floor"] + 1)) / 2
            elif moving and st["dir"] == P.DIR_DOWN and st["floor"] > 1:
                y = (y + self.floor_y(st["floor"] - 1)) / 2

            if st["state"] == P.STATE_DOOR:
                color, label = COLOR_CAR_DOOR, "◀ ▶"
            else:
                color = COLOR_CAR
                label = {P.DIR_UP: "▲", P.DIR_DOWN: "▼"}.get(st["dir"], "")

        c.create_rectangle(SHAFT_X0 + 8, y - CAR_H, SHAFT_X1 - 8, y - 2,
                           fill=color, outline="#1e3a8a", width=2)
        c.create_text((SHAFT_X0 + SHAFT_X1) / 2, y - CAR_H / 2, text=label,
                      font=("Segoe UI", 16, "bold"), fill="white")

    def update_call_lamps(self):
        st = self.status
        for f, (lamp, item) in self.call_lamps.items():
            on = bool(st and st["requests"][f - 1])
            lamp.itemconfig(item, fill=COLOR_LAMP_ON if on else COLOR_LAMP_OFF)

    # ------------------------------------------------------------------
    # 연결
    # ------------------------------------------------------------------
    def refresh_ports(self):
        ports = list_ports()
        self.port_map = {}
        labels = []
        for dev, desc in ports:
            label = "{} - {}".format(dev, desc)
            self.port_map[label] = dev
            labels.append(label)
        self.port_combo["values"] = labels

        # STLink 포트가 있으면 자동 선택
        current = self.port_var.get()
        if current not in self.port_map:
            stlink = [l for l in labels if "STLink" in l or "ST-Link" in l]
            if stlink:
                self.port_var.set(stlink[0])
            elif labels:
                self.port_var.set(labels[0])
            else:
                self.port_var.set("")

    def toggle_connect(self):
        if self.worker.is_open:
            self.disconnect()
        else:
            self.connect()

    def connect(self):
        label = self.port_var.get()
        port = self.port_map.get(label)
        if not port:
            messagebox.showwarning("연결", "COM 포트를 선택하세요.")
            return
        try:
            self.worker.open(port, int(self.baud_var.get()))
        except serial.SerialException as e:
            messagebox.showerror("연결 실패",
                                 "{} 를 열 수 없습니다.\n다른 터미널 프로그램이 포트를 사용 중인지 확인하세요.\n\n{}".format(port, e))
            return
        self.log("{} 연결 ({} bps)".format(port, self.baud_var.get()), "info")
        self._set_connected(True)
        self._restart_polling()

    def disconnect(self, reason=None):
        self._stop_polling()
        self.worker.close()
        self._cancel_all_pending()
        self._set_connected(False)
        self.log("연결 해제" + (" ({})".format(reason) if reason else ""),
                 "err" if reason else "info")

    def _set_connected(self, connected):
        state = "normal" if connected else "disabled"
        for w in self.control_widgets:
            w.config(state=state)
        combo_state = "disabled" if connected else "readonly"
        self.port_combo.config(state=combo_state)
        self.baud_combo.config(state=combo_state)
        self.refresh_btn.config(state="disabled" if connected else "normal")
        self.connect_btn.config(text="해제" if connected else "연결")
        self.conn_var.set("● 연결됨" if connected else "○ 연결 안 됨")
        self.conn_label.config(foreground="#008800" if connected else "#cc0000")
        if not connected:
            self.link_var.set("-")

    # ------------------------------------------------------------------
    # 자동 조회
    # ------------------------------------------------------------------
    def _stop_polling(self):
        for after_id in self.poll_ids:
            self.after_cancel(after_id)
        self.poll_ids = []

    def _restart_polling(self):
        self._stop_polling()
        if self.worker.is_open and self.auto_var.get():
            self.poll_ids = [self.after(0, self._poll_status),
                             self.after(50, self._poll_sensor)]

    def _poll_status(self):
        self._poll_send(P.CMD_ELEV_STATUS_REQ)
        self.poll_ids[0] = self.after(STATUS_PERIOD_MS, self._poll_status)

    def _poll_sensor(self):
        self._poll_send(P.CMD_TEMP_HUMID_REQ)
        self._poll_send(P.CMD_TIME_REQ)
        self.poll_ids[1] = self.after(SENSOR_PERIOD_MS, self._poll_sensor)

    def _poll_send(self, cmd):
        # 이전 요청 응답을 아직 기다리는 중이면 또 보내지 않음 (보드 큐 넘침 방지)
        if self.pending[P.response_cmd(cmd)]:
            return
        self.send_request(cmd, quiet=True)

    # ------------------------------------------------------------------
    # 송신
    # ------------------------------------------------------------------
    def send_request(self, cmd, payload=b"", info=None, quiet=False):
        frame = P.build_frame(cmd, payload)
        try:
            self.worker.send(frame)
        except Exception as e:
            self.disconnect("송신 오류: {}".format(e))
            return
        if not quiet or self.poll_log_var.get():
            self.log("TX: " + P.to_hex(frame), "tx")

        rsp = P.response_cmd(cmd)
        after_id = self.after(RESPONSE_TIMEOUT_MS, lambda: self._on_timeout(rsp, cmd))
        self.pending[rsp].append((after_id, cmd, info))

    def call_floor(self, floor):
        self.send_request(P.CMD_ELEV_CALL, bytes([floor]), info={"floor": floor})

    def _on_timeout(self, rsp, cmd):
        q = self.pending[rsp]
        if not q:
            return
        q.popleft()
        self.link_var.set("응답 없음 (0x{:02X})".format(cmd))
        if cmd not in POLL_CMDS or self.poll_log_var.get():
            self.log("TIMEOUT: CMD 0x{:02X} 응답 없음 ({} ms)".format(cmd, RESPONSE_TIMEOUT_MS), "err")

    def _cancel_all_pending(self):
        for q in self.pending.values():
            for after_id, _, _ in q:
                self.after_cancel(after_id)
        self.pending.clear()

    # ------------------------------------------------------------------
    # 수신 (메인 스레드에서 큐 확인)
    # ------------------------------------------------------------------
    def poll_events(self):
        try:
            while True:
                ev = self.worker.events.get_nowait()
                self.handle_event(ev)
        except queue.Empty:
            pass
        self.after(POLL_MS, self.poll_events)

    def handle_event(self, ev):
        kind = ev[0]
        if kind == "frame":
            _, cmd, payload, raw = ev
            self.handle_response(cmd, payload, raw)
        elif kind == "cksum_err":
            self.log("CKSUM ERR: " + P.to_hex(ev[1]), "err")
        elif kind == "error":
            self.disconnect("포트 오류: {}".format(ev[1]))

    def handle_response(self, cmd, payload, raw):
        req_cmd, info = None, None
        q = self.pending.get(cmd)
        if q:
            after_id, req_cmd, info = q.popleft()
            self.after_cancel(after_id)
            self.link_var.set("정상")

        quiet = (req_cmd in POLL_CMDS) and not self.poll_log_var.get()
        if not quiet:
            self.log("RX: " + P.to_hex(raw), "rx")
        if req_cmd is None:
            self.log("요청하지 않은 응답: CMD 0x{:02X}".format(cmd), "info")

        try:
            if cmd == P.CMD_ELEV_STATUS_RSP:
                self.apply_status(P.parse_elev_status(payload))

            elif cmd == P.CMD_ELEV_CALL_RSP:
                floor = info["floor"] if info else "?"
                if payload and payload[0] == P.RSP_OK:
                    self.log("{}F 호출 접수".format(floor), "info")
                else:
                    self.log("{}F 호출 무시됨 (현재 층 / 진행 방향 반대 / 위치 찾는 중)".format(floor), "err")

            elif cmd == P.CMD_TEMP_HUMID_RSP:
                th = P.parse_temp_humid(payload)
                self.temp_var.set("- ℃ / - % (측정 전)" if th is None
                                  else "{} ℃ / {} %".format(*th))

            elif cmd == P.CMD_DISTANCE_RSP:
                dist = P.parse_distance(payload)
                self.dist_var.set("-- cm" if dist is None else "{} cm".format(dist))

            elif cmd == P.CMD_TIME_RSP:
                date_s, time_s = P.parse_time(payload)
                self.date_var.set(date_s)
                self.time_var.set(time_s)

            else:
                self.log("알 수 없는 CMD 0x{:02X}".format(cmd), "err")
        except (ValueError, IndexError) as e:
            self.log("응답 해석 오류 (CMD 0x{:02X}): {}".format(cmd, e), "err")

    def apply_status(self, st):
        prev = self.status
        self.status = st

        self.floor_var.set("--" if st["floor"] is None else "{}F".format(st["floor"]))
        self.state_var.set(P.STATE_TEXT.get(st["state"], "?"))
        self.dir_var.set(P.DIR_TEXT.get(st["dir"], "?"))
        self.dist_var.set("-- cm" if st["distance"] is None else "{} cm".format(st["distance"]))

        # 층 도착 로그
        if (prev is not None and st["state"] == P.STATE_DOOR
                and prev["state"] != P.STATE_DOOR and st["floor"] is not None):
            self.log("{}F 도착".format(st["floor"]), "info")

        self.draw_shaft()
        self.update_call_lamps()

    # ------------------------------------------------------------------
    # 공통
    # ------------------------------------------------------------------
    def log(self, msg, tag="info"):
        ts = time.strftime("%H:%M:%S")
        self.log_text.config(state="normal")
        self.log_text.insert("end", "[{}] {}\n".format(ts, msg), tag)
        self.log_text.see("end")
        self.log_text.config(state="disabled")

    def clear_log(self):
        self.log_text.config(state="normal")
        self.log_text.delete("1.0", "end")
        self.log_text.config(state="disabled")

    def on_close(self):
        self._stop_polling()
        self.worker.close()
        self.destroy()


if __name__ == "__main__":
    App().mainloop()
