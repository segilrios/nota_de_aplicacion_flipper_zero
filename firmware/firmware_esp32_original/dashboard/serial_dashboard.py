#!/usr/bin/env python3
"""
Desktop serial dashboard for the ESP32/ESP32-C3 + WS8856 controller.
"""

from __future__ import annotations

import queue
import re
import threading
from datetime import datetime
from pathlib import Path
import tkinter as tk
from tkinter import END, filedialog, messagebox, ttk

try:
    import serial
    from serial.tools import list_ports
except ImportError as exc:
    raise SystemExit("Missing pyserial. Run: pip install -r requirements.txt") from exc


BAUD_RATES = ["115200", "57600", "38400", "19200", "9600"]
STATE_RE = re.compile(r"state=(?P<state>\S+).*tx_arm=(?P<tx_arm>\S+)")
WIFI_AP_RE = re.compile(
    r'ssid="(?P<ssid>.*)" bssid=(?P<bssid>[0-9a-fA-F:]+) ch=(?P<ch>\d+) rssi=(?P<rssi>-?\d+) auth=(?P<auth>\S+)'
)
WIFI_CH_RE = re.compile(r"ch=(?P<ch>\d+) aps=(?P<aps>\d+) peak_rssi=(?P<rssi>-?\d+)")
BT_DEV_RE = re.compile(
    r'name="(?P<name>.*)" addr=(?P<addr>[0-9a-fA-F:]+) type=(?P<type>\S+) rssi=(?P<rssi>-?\d+) adv_len=(?P<adv>\d+)'
)
RADIO_DIAG_RE = re.compile(r"tx=(?P<tx>\d+) rx=(?P<rx>\d+) rx_ratio=(?P<ratio>\d+) errors=(?P<errors>\d+).*baud=(?P<baud>\d+)")
AUDIT_RE = re.compile(r'area=(?P<area>\S+) severity=(?P<severity>\S+).*note="(?P<note>.*)"')


COMMAND_GROUPS = {
    "Controller": [
        ("Status", "status"),
        ("Help", "help"),
        ("Version", "version"),
        ("Stop", "stop"),
    ],
    "WS8856": [
        ("Ping", "radio_ping"),
        ("Radio Status", "radio_status"),
        ("Radio Diag", "radio_diag"),
        ("Scan Start", "scan_start"),
        ("Scan Stop", "scan_stop"),
        ("Reset Radio", "reset_radio"),
        ("TX Test", "tx_test hello"),
    ],
    "2.4 GHz Wi-Fi": [
        ("Wi-Fi Scan", "wifi_scan"),
        ("Analyze Channels", "wifi_analyze"),
        ("Channel Table", "wifi_channels"),
    ],
    "Bluetooth LE": [
        ("BLE Scan", "bt_scan"),
    ],
    "Security Audit": [
        ("Run Audit", "security_audit"),
    ],
}


class SerialDashboard(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("ESP32 WS8856 Control Dashboard")
        self.geometry("1120x720")
        self.minsize(940, 600)

        self.serial_port: serial.Serial | None = None
        self.reader: threading.Thread | None = None
        self.stop_event = threading.Event()
        self.log_queue: queue.Queue[str] = queue.Queue()
        self.log_lines: list[str] = []

        self.port_var = tk.StringVar()
        self.baud_var = tk.StringVar(value="115200")
        self.connection_var = tk.StringVar(value="Disconnected")
        self.state_var = tk.StringVar(value="UNKNOWN")
        self.arm_var = tk.StringVar(value="inactive")
        self.uptime_var = tk.StringVar(value="-")
        self.wifi_summary_var = tk.StringVar(value="No scan yet")
        self.bt_summary_var = tk.StringVar(value="No BLE scan yet")
        self.radio_summary_var = tk.StringVar(value="No radio diagnostic yet")
        self.audit_summary_var = tk.StringVar(value="No audit run yet")
        self.command_var = tk.StringVar()

        self._configure_style()
        self._build_ui()
        self.refresh_ports()
        self.after(80, self._drain_log_queue)
        self.protocol("WM_DELETE_WINDOW", self.close)

    def _configure_style(self) -> None:
        self.configure(bg="#eef2f6")
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("TFrame", background="#eef2f6")
        style.configure("Panel.TFrame", background="#ffffff", relief="flat")
        style.configure("TLabel", background="#eef2f6", foreground="#17202a", font=("Segoe UI", 10))
        style.configure("Panel.TLabel", background="#ffffff", foreground="#17202a", font=("Segoe UI", 10))
        style.configure("Title.TLabel", background="#eef2f6", foreground="#17202a", font=("Segoe UI", 18, "bold"))
        style.configure("Metric.TLabel", background="#ffffff", foreground="#0f172a", font=("Segoe UI", 14, "bold"))
        style.configure("Caption.TLabel", background="#ffffff", foreground="#64748b", font=("Segoe UI", 9))
        style.configure("TButton", font=("Segoe UI", 10), padding=(10, 7))
        style.configure("Accent.TButton", background="#2563eb", foreground="#ffffff")
        style.map("Accent.TButton", background=[("active", "#1d4ed8")])
        style.configure("Treeview", font=("Consolas", 10), rowheight=24)
        style.configure("Treeview.Heading", font=("Segoe UI", 10, "bold"))

    def _build_ui(self) -> None:
        self.columnconfigure(0, weight=1)
        self.rowconfigure(2, weight=1)

        header = ttk.Frame(self, padding=(16, 14, 16, 8))
        header.grid(row=0, column=0, sticky="ew")
        header.columnconfigure(0, weight=1)
        ttk.Label(header, text="ESP32 WS8856 Control Dashboard", style="Title.TLabel").grid(row=0, column=0, sticky="w")

        conn = ttk.Frame(header)
        conn.grid(row=0, column=1, sticky="e")
        ttk.Label(conn, text="Port").grid(row=0, column=0, padx=(0, 6))
        self.port_combo = ttk.Combobox(conn, textvariable=self.port_var, width=18, state="readonly")
        self.port_combo.grid(row=0, column=1)
        ttk.Button(conn, text="Refresh", command=self.refresh_ports).grid(row=0, column=2, padx=6)
        ttk.Label(conn, text="Baud").grid(row=0, column=3, padx=(10, 6))
        ttk.Combobox(conn, textvariable=self.baud_var, values=BAUD_RATES, width=9).grid(row=0, column=4)
        self.connect_button = ttk.Button(conn, text="Connect", style="Accent.TButton", command=self.toggle_connection)
        self.connect_button.grid(row=0, column=5, padx=(10, 0))

        metrics = ttk.Frame(self, padding=(16, 0, 16, 10))
        metrics.grid(row=1, column=0, sticky="ew")
        for idx in range(4):
            metrics.columnconfigure(idx, weight=1)
        self._metric(metrics, "Connection", self.connection_var, 0)
        self._metric(metrics, "State", self.state_var, 1)
        self._metric(metrics, "TX_ARM", self.arm_var, 2)
        self._metric(metrics, "Uptime", self.uptime_var, 3)

        body = ttk.PanedWindow(self, orient=tk.HORIZONTAL)
        body.grid(row=2, column=0, sticky="nsew", padx=16, pady=(0, 12))

        left_outer = ttk.Frame(body, style="Panel.TFrame")
        left_outer.rowconfigure(0, weight=1)
        left_outer.columnconfigure(0, weight=1)
        body.add(left_outer, weight=1)

        canvas = tk.Canvas(left_outer, bg="#ffffff", highlightthickness=0, width=220)
        canvas.grid(row=0, column=0, sticky="nsew")
        left_scroll = ttk.Scrollbar(left_outer, orient=tk.VERTICAL, command=canvas.yview)
        left_scroll.grid(row=0, column=1, sticky="ns")
        canvas.configure(yscrollcommand=left_scroll.set)
        left = ttk.Frame(canvas, style="Panel.TFrame", padding=12)
        left_window = canvas.create_window((0, 0), window=left, anchor="nw")
        left.columnconfigure(0, weight=1)

        def _sync_scroll_region(_event=None) -> None:
            canvas.configure(scrollregion=canvas.bbox("all"))
            canvas.itemconfigure(left_window, width=canvas.winfo_width())

        def _wheel(event: tk.Event) -> None:
            canvas.yview_scroll(int(-1 * (event.delta / 120)), "units")

        left.bind("<Configure>", _sync_scroll_region)
        canvas.bind("<Configure>", _sync_scroll_region)
        canvas.bind_all("<MouseWheel>", _wheel)

        row = 0
        for group, commands in COMMAND_GROUPS.items():
            ttk.Label(left, text=group, style="Caption.TLabel").grid(row=row, column=0, sticky="w", pady=(4, 5))
            row += 1
            for label, command in commands:
                ttk.Button(left, text=label, command=lambda value=command: self.send_command(value)).grid(
                    row=row, column=0, sticky="ew", pady=3
                )
                row += 1
            ttk.Separator(left).grid(row=row, column=0, sticky="ew", pady=8)
            row += 1

        ttk.Button(left, text="Save Log", command=self.save_log).grid(row=row, column=0, sticky="ew", pady=3)
        ttk.Button(left, text="Clear Log", command=self.clear_log).grid(row=row + 1, column=0, sticky="ew", pady=3)

        right = ttk.Frame(body)
        right.rowconfigure(0, weight=1)
        right.columnconfigure(0, weight=1)
        body.add(right, weight=4)

        notebook = ttk.Notebook(right)
        notebook.grid(row=0, column=0, sticky="nsew")

        console_tab = ttk.Frame(notebook, padding=8)
        console_tab.rowconfigure(0, weight=1)
        console_tab.columnconfigure(0, weight=1)
        notebook.add(console_tab, text="Serial Console")

        self.log_text = tk.Text(
            console_tab,
            wrap="word",
            undo=False,
            bg="#0f172a",
            fg="#dbeafe",
            insertbackground="#dbeafe",
            selectbackground="#334155",
            relief="flat",
            font=("Consolas", 10),
            padx=10,
            pady=10,
        )
        self.log_text.grid(row=0, column=0, sticky="nsew")
        log_scroll = ttk.Scrollbar(console_tab, orient=tk.VERTICAL, command=self.log_text.yview)
        log_scroll.grid(row=0, column=1, sticky="ns")
        self.log_text.configure(yscrollcommand=log_scroll.set)

        wifi_tab = ttk.Frame(notebook, padding=8)
        wifi_tab.rowconfigure(1, weight=1)
        wifi_tab.columnconfigure(0, weight=1)
        notebook.add(wifi_tab, text="2.4 GHz Wi-Fi")

        ttk.Label(wifi_tab, textvariable=self.wifi_summary_var).grid(row=0, column=0, sticky="w", pady=(0, 8))
        self.wifi_tree = ttk.Treeview(
            wifi_tab,
            columns=("ssid", "bssid", "channel", "rssi", "auth"),
            show="headings",
            height=12,
        )
        for col, title, width in [
            ("ssid", "SSID", 260),
            ("bssid", "BSSID", 150),
            ("channel", "Channel", 80),
            ("rssi", "RSSI", 80),
            ("auth", "Auth", 110),
        ]:
            self.wifi_tree.heading(col, text=title)
            self.wifi_tree.column(col, width=width, anchor="w")
        self.wifi_tree.grid(row=1, column=0, sticky="nsew")
        wifi_scroll = ttk.Scrollbar(wifi_tab, orient=tk.VERTICAL, command=self.wifi_tree.yview)
        wifi_scroll.grid(row=1, column=1, sticky="ns")
        self.wifi_tree.configure(yscrollcommand=wifi_scroll.set)

        radio_tab = ttk.Frame(notebook, padding=8)
        radio_tab.rowconfigure(1, weight=1)
        radio_tab.columnconfigure(0, weight=1)
        notebook.add(radio_tab, text="WS8856 Radio")
        ttk.Label(radio_tab, textvariable=self.radio_summary_var).grid(row=0, column=0, sticky="w", pady=(0, 8))
        self.radio_text = tk.Text(
            radio_tab,
            wrap="word",
            bg="#ffffff",
            fg="#17202a",
            relief="flat",
            font=("Consolas", 10),
            padx=10,
            pady=10,
        )
        self.radio_text.grid(row=1, column=0, sticky="nsew")
        radio_scroll = ttk.Scrollbar(radio_tab, orient=tk.VERTICAL, command=self.radio_text.yview)
        radio_scroll.grid(row=1, column=1, sticky="ns")
        self.radio_text.configure(yscrollcommand=radio_scroll.set)

        bt_tab = ttk.Frame(notebook, padding=8)
        bt_tab.rowconfigure(1, weight=1)
        bt_tab.columnconfigure(0, weight=1)
        notebook.add(bt_tab, text="Bluetooth LE")
        ttk.Label(bt_tab, textvariable=self.bt_summary_var).grid(row=0, column=0, sticky="w", pady=(0, 8))
        self.bt_tree = ttk.Treeview(
            bt_tab,
            columns=("name", "addr", "type", "rssi", "adv"),
            show="headings",
            height=12,
        )
        for col, title, width in [
            ("name", "Name", 260),
            ("addr", "Address", 150),
            ("type", "Type", 100),
            ("rssi", "RSSI", 80),
            ("adv", "Adv Len", 80),
        ]:
            self.bt_tree.heading(col, text=title)
            self.bt_tree.column(col, width=width, anchor="w")
        self.bt_tree.grid(row=1, column=0, sticky="nsew")
        bt_scroll = ttk.Scrollbar(bt_tab, orient=tk.VERTICAL, command=self.bt_tree.yview)
        bt_scroll.grid(row=1, column=1, sticky="ns")
        self.bt_tree.configure(yscrollcommand=bt_scroll.set)

        audit_tab = ttk.Frame(notebook, padding=8)
        audit_tab.rowconfigure(1, weight=1)
        audit_tab.columnconfigure(0, weight=1)
        notebook.add(audit_tab, text="Security Audit")
        ttk.Label(audit_tab, textvariable=self.audit_summary_var).grid(row=0, column=0, sticky="w", pady=(0, 8))
        self.audit_tree = ttk.Treeview(
            audit_tab,
            columns=("area", "severity", "detail"),
            show="headings",
            height=12,
        )
        for col, title, width in [
            ("area", "Area", 120),
            ("severity", "Severity", 90),
            ("detail", "Finding", 520),
        ]:
            self.audit_tree.heading(col, text=title)
            self.audit_tree.column(col, width=width, anchor="w")
        self.audit_tree.grid(row=1, column=0, sticky="nsew")
        audit_scroll = ttk.Scrollbar(audit_tab, orient=tk.VERTICAL, command=self.audit_tree.yview)
        audit_scroll.grid(row=1, column=1, sticky="ns")
        self.audit_tree.configure(yscrollcommand=audit_scroll.set)

        bottom = ttk.Frame(self, padding=(16, 0, 16, 14))
        bottom.grid(row=3, column=0, sticky="ew")
        bottom.columnconfigure(0, weight=1)
        entry = ttk.Entry(bottom, textvariable=self.command_var, font=("Consolas", 10))
        entry.grid(row=0, column=0, sticky="ew")
        entry.bind("<Return>", lambda _event: self.send_from_entry())
        ttk.Button(bottom, text="Send", style="Accent.TButton", command=self.send_from_entry).grid(
            row=0, column=1, padx=(8, 0)
        )

    def _metric(self, parent: ttk.Frame, label: str, var: tk.StringVar, col: int) -> None:
        frame = ttk.Frame(parent, style="Panel.TFrame", padding=12)
        frame.grid(row=0, column=col, sticky="ew", padx=(0 if col == 0 else 8, 0))
        ttk.Label(frame, text=label, style="Caption.TLabel").grid(row=0, column=0, sticky="w")
        ttk.Label(frame, textvariable=var, style="Metric.TLabel").grid(row=1, column=0, sticky="w")

    def refresh_ports(self) -> None:
        ports = [port.device for port in list_ports.comports()]
        self.port_combo["values"] = ports
        if ports and not self.port_var.get():
            self.port_var.set(ports[0])
        elif not ports:
            self.port_var.set("")

    def toggle_connection(self) -> None:
        if self.serial_port and self.serial_port.is_open:
            self.disconnect()
        else:
            self.connect()

    def connect(self) -> None:
        port = self.port_var.get().strip()
        if not port:
            messagebox.showwarning("Serial port", "Select a serial port first.")
            return
        try:
            baud = int(self.baud_var.get())
            self.serial_port = serial.Serial(port, baud, timeout=0.2)
        except (ValueError, serial.SerialException) as exc:
            messagebox.showerror("Connection failed", str(exc))
            return

        self.stop_event.clear()
        self.reader = threading.Thread(target=self._reader_loop, daemon=True)
        self.reader.start()
        self.connection_var.set(f"Connected {port}")
        self.connect_button.configure(text="Disconnect")
        self._append_log(f"[{self._time()}] [APP] Connected to {port} @ {self.baud_var.get()}")
        self.after(5200, lambda: self.send_command("status"))

    def disconnect(self) -> None:
        self.stop_event.set()
        if self.serial_port:
            try:
                self.serial_port.close()
            except serial.SerialException:
                pass
        self.serial_port = None
        self.connection_var.set("Disconnected")
        self.connect_button.configure(text="Connect")
        self._append_log(f"[{self._time()}] [APP] Disconnected")

    def _reader_loop(self) -> None:
        assert self.serial_port is not None
        while not self.stop_event.is_set():
            try:
                raw = self.serial_port.readline()
            except serial.SerialException as exc:
                self.log_queue.put(f"[{self._time()}] [ERROR] {exc}")
                self.stop_event.set()
                break
            if raw:
                self.log_queue.put(f"[{self._time()}] {raw.decode(errors='replace').rstrip()}")

    def _drain_log_queue(self) -> None:
        while True:
            try:
                line = self.log_queue.get_nowait()
            except queue.Empty:
                break
            self._append_log(line)
            self._parse_line(line)
        self.after(80, self._drain_log_queue)

    def _parse_line(self, line: str) -> None:
        if "[STATE]" in line or "[STATUS]" in line:
            match = STATE_RE.search(line)
            if match:
                self.state_var.set(match.group("state"))
                self.arm_var.set(match.group("tx_arm"))
            uptime_match = re.search(r"uptime=(\d+)", line)
            if uptime_match:
                self.uptime_var.set(f"{uptime_match.group(1)} s")

        if "[WIFI_SCAN] start" in line:
            self._clear_wifi_rows()
            self.wifi_summary_var.set("Scanning 2.4 GHz...")
        elif "[WIFI_SUMMARY]" in line:
            self.wifi_summary_var.set(line.split("] ", 1)[-1])
        elif "[WIFI_AP]" in line:
            match = WIFI_AP_RE.search(line)
            if match:
                self.wifi_tree.insert(
                    "",
                    END,
                    values=(
                        match.group("ssid"),
                        match.group("bssid"),
                        match.group("ch"),
                        match.group("rssi"),
                        match.group("auth"),
                    ),
                )
        elif "[WIFI_CH]" in line:
            match = WIFI_CH_RE.search(line)
            if match and int(match.group("aps")) > 0:
                self.wifi_summary_var.set(
                    f"Channel {match.group('ch')}: {match.group('aps')} APs, peak {match.group('rssi')} dBm"
                )
        elif "[RADIO_DIAG]" in line:
            self.radio_text.insert(END, line + "\n")
            self.radio_text.see(END)
            match = RADIO_DIAG_RE.search(line)
            if match:
                self.radio_summary_var.set(
                    f"TX {match.group('tx')} | RX {match.group('rx')} | RX ratio {match.group('ratio')}% | baud {match.group('baud')}"
                )
        elif "[RADIO_HINT]" in line or "[RADIO_RX]" in line or "[RADIO_TX]" in line:
            self.radio_text.insert(END, line + "\n")
            self.radio_text.see(END)
        elif "[BT_SCAN] start" in line:
            self._clear_bt_rows()
            self.bt_summary_var.set("Scanning BLE advertisements...")
        elif "[BT_SUMMARY]" in line:
            self.bt_summary_var.set(line.split("] ", 1)[-1])
        elif "[BT_DEV]" in line:
            match = BT_DEV_RE.search(line)
            if match:
                self.bt_tree.insert(
                    "",
                    END,
                    values=(
                        match.group("name"),
                        match.group("addr"),
                        match.group("type"),
                        match.group("rssi"),
                        match.group("adv"),
                    ),
                )
        elif "[AUDIT] start" in line:
            self._clear_audit_rows()
            self.audit_summary_var.set("Audit running...")
        elif "[AUDIT] done" in line:
            self.audit_summary_var.set("Audit complete")
        elif "[AUDIT_FINDING]" in line:
            match = AUDIT_RE.search(line)
            if match:
                self.audit_tree.insert("", END, values=(match.group("area"), match.group("severity"), match.group("note")))

    def _clear_wifi_rows(self) -> None:
        for item in self.wifi_tree.get_children():
            self.wifi_tree.delete(item)

    def _clear_bt_rows(self) -> None:
        for item in self.bt_tree.get_children():
            self.bt_tree.delete(item)

    def _clear_audit_rows(self) -> None:
        for item in self.audit_tree.get_children():
            self.audit_tree.delete(item)

    def send_from_entry(self) -> None:
        command = self.command_var.get().strip()
        if command:
            self.send_command(command)
            self.command_var.set("")

    def send_command(self, command: str) -> None:
        if not self.serial_port or not self.serial_port.is_open:
            self._append_log(f"[{self._time()}] [APP] Not connected: {command}")
            return
        try:
            self.serial_port.write((command + "\n").encode("utf-8"))
            self.serial_port.flush()
        except serial.SerialException as exc:
            self._append_log(f"[{self._time()}] [ERROR] {exc}")
            return
        self._append_log(f"[{self._time()}] [SENT] {command}")

    def _append_log(self, line: str) -> None:
        self.log_lines.append(line)
        self.log_text.insert(END, line + "\n")
        self.log_text.see(END)

    def save_log(self) -> None:
        default = f"serial_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.txt"
        path = filedialog.asksaveasfilename(
            title="Save serial log",
            initialfile=default,
            defaultextension=".txt",
            filetypes=[("Text files", "*.txt"), ("All files", "*.*")],
        )
        if path:
            Path(path).write_text("\n".join(self.log_lines) + "\n", encoding="utf-8")
            self._append_log(f"[{self._time()}] [APP] Log saved: {path}")

    def clear_log(self) -> None:
        self.log_lines.clear()
        self.log_text.delete("1.0", END)

    def close(self) -> None:
        self.disconnect()
        self.destroy()

    @staticmethod
    def _time() -> str:
        return datetime.now().strftime("%H:%M:%S")


if __name__ == "__main__":
    SerialDashboard().mainloop()
