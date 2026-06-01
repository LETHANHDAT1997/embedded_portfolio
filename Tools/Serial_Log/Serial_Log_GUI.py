import json
import re
import serial
import serial.tools.list_ports
import sys
import threading
import os
import codecs
import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox, filedialog
from datetime import datetime

# ─────────────────────────────────────────────
#  Constants & Theme
# ─────────────────────────────────────────────
CONFIG_FILE = "config.json"

THEME = {
    "bg":           "#0d1117",
    "bg_panel":     "#161b22",
    "bg_input":     "#1c2128",
    "bg_button":    "#21262d",
    "border":       "#30363d",
    "accent":       "#58a6ff",
    "accent_green": "#3fb950",
    "accent_red":   "#f85149",
    "accent_amber": "#d29922",
    "text":         "#e6edf3",
    "text_dim":     "#8b949e",
    "text_rx":      "#79c0ff",   # incoming bytes
    "text_tx":      "#56d364",   # outgoing bytes
    "text_sys":     "#e3b341",   # system / status messages
    "text_err":     "#f85149",   # errors
    "font_mono":    ("Consolas", 10),
    "font_ui":      ("Segoe UI", 9),
    "font_ui_bold": ("Segoe UI", 9, "bold"),
    "font_title":   ("Segoe UI", 10, "bold"),
}

# ─────────────────────────────────────────────
#  ANSI escape-code parser
# ─────────────────────────────────────────────
# Matches CSI SGR sequences: ESC [ <params> m
_ANSI_RE = re.compile(r'\x1b\[([0-9;]*)m')

# Matches a *partial* ANSI escape at the very end of a string —
# i.e. the sequence started but the terminating 'm' hasn't arrived yet.
# Used to hold incomplete sequences in a carry buffer across read() calls.
_ANSI_TAIL_RE = re.compile(r'(\x1b[\[0-9;]*)$')

# SGR code → CSS colour (GitHub Dark palette, matches THEME)
_ANSI_COLOURS: dict[str, str] = {
    # Reset / bold handled separately (code "0" / "1")
    "30": "#6e7681",   # black  → dark grey
    "31": "#f85149",   # red
    "32": "#3fb950",   # green
    "33": "#d29922",   # yellow
    "34": "#58a6ff",   # blue
    "35": "#bc8cff",   # magenta
    "36": "#39c5cf",   # cyan
    "37": "#e6edf3",   # white
    # Bright variants
    "90": "#8b949e",   # bright black  (grey)
    "91": "#ff7b72",   # bright red
    "92": "#56d364",   # bright green
    "93": "#e3b341",   # bright yellow
    "94": "#79c0ff",   # bright blue
    "95": "#d2a8ff",   # bright magenta
    "96": "#56d4dd",   # bright cyan
    "97": "#f0f6fc",   # bright white
}


# ─────────────────────────────────────────────
#  Config helpers  (reused from original)
# ─────────────────────────────────────────────
def read_config(filename: str) -> dict:
    try:
        with open(filename, "r", encoding="utf-8") as f:
            return json.load(f)
    except (FileNotFoundError, json.JSONDecodeError):
        return {}


def write_config(filename: str, cfg: dict) -> None:
    with open(filename, "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent=4)


# ─────────────────────────────────────────────
#  Main Application Window
# ─────────────────────────────────────────────
class SerialGUI(tk.Tk):
    def __init__(self):
        super().__init__()

        self.title("Serial Terminal")
        self.geometry("1280x720")
        self.minsize(800, 480)
        self.configure(bg=THEME["bg"])

        # ── serial state ──
        self.ser: serial.Serial | None = None
        self.rx_thread: threading.Thread | None = None
        self.connected = False

        # ── config ──
        script_dir = os.path.dirname(os.path.abspath(__file__))
        self.config_path = os.path.join(script_dir, CONFIG_FILE)
        self.config = read_config(self.config_path)

        # ── line ending / display vars ──
        self.line_ending_var = tk.StringVar(value="CRLF")
        self.display_mode_var = tk.StringVar(value="auto")
        self.timestamp_var = tk.BooleanVar(value=False)
        self.autoscroll_var = tk.BooleanVar(value=True)
        self.local_echo_var = tk.BooleanVar(value=False)

        # ── ANSI tag registry (populated lazily as new colours arrive) ──
        self._ansi_tags: set[str] = set()
        self._ansi_state: str | None = None   # current active CSS colour from ANSI stream
        self._rx_buf: str = ""                # incomplete ANSI sequence carry buffer

        # ── build UI ──
        self._apply_ttk_style()
        self._build_ui()
        self._refresh_ports()

        self.protocol("WM_DELETE_WINDOW", self._on_close)

    # ─────────────────────────────────────────
    #  ttk style
    # ─────────────────────────────────────────
    def _apply_ttk_style(self):
        style = ttk.Style(self)
        style.theme_use("clam")

        style.configure(".",
                        background=THEME["bg_panel"],
                        foreground=THEME["text"],
                        fieldbackground=THEME["bg_input"],
                        bordercolor=THEME["border"],
                        darkcolor=THEME["bg_panel"],
                        lightcolor=THEME["bg_panel"],
                        troughcolor=THEME["bg"],
                        selectbackground=THEME["accent"],
                        selectforeground="#ffffff",
                        font=THEME["font_ui"])

        style.configure("TFrame",  background=THEME["bg_panel"])
        style.configure("TLabel",  background=THEME["bg_panel"], foreground=THEME["text"])
        style.configure("TLabelframe",
                        background=THEME["bg_panel"],
                        foreground=THEME["text_dim"],
                        bordercolor=THEME["border"])
        style.configure("TLabelframe.Label",
                        background=THEME["bg_panel"],
                        foreground=THEME["text_dim"],
                        font=THEME["font_ui"])
        style.configure("TCheckbutton",
                        background=THEME["bg_panel"],
                        foreground=THEME["text"])
        style.map("TCheckbutton",
                  background=[("active", THEME["bg_panel"])])

        # Combobox
        style.configure("TCombobox",
                        fieldbackground=THEME["bg_input"],
                        background=THEME["bg_button"],
                        foreground=THEME["text"],
                        arrowcolor=THEME["text_dim"],
                        bordercolor=THEME["border"],
                        insertcolor=THEME["text"])
        style.map("TCombobox",
                  fieldbackground=[("readonly", THEME["bg_input"])],
                  foreground=[("readonly", THEME["text"])],
                  selectbackground=[("readonly", THEME["accent"])])

        # Scrollbar
        style.configure("TScrollbar",
                        background=THEME["bg_button"],
                        troughcolor=THEME["bg"],
                        bordercolor=THEME["border"],
                        arrowcolor=THEME["text_dim"])

        # Separator
        style.configure("TSeparator", background=THEME["border"])

        # Spinbox
        style.configure("TSpinbox",
                        fieldbackground=THEME["bg_input"],
                        foreground=THEME["text"],
                        background=THEME["bg_button"],
                        arrowcolor=THEME["text_dim"],
                        bordercolor=THEME["border"])

    # ─────────────────────────────────────────
    #  UI layout
    # ─────────────────────────────────────────
    def _build_ui(self):
        # ── top: connection bar ──
        self._build_toolbar()

        # ── middle: paned (terminal | settings) ──
        main_frame = tk.Frame(self, bg=THEME["bg"])
        main_frame.pack(fill="both", expand=True, padx=6, pady=(0, 4))

        self.paned = tk.PanedWindow(main_frame, orient="horizontal",
                                    bg=THEME["bg"], sashwidth=4,
                                    sashrelief="flat", bd=0)
        self.paned.pack(fill="both", expand=True)

        # left: terminal
        left = tk.Frame(self.paned, bg=THEME["bg"])
        self.paned.add(left, minsize=400, stretch="always")
        self._build_terminal(left)

        # right: settings panel
        right = tk.Frame(self.paned, bg=THEME["bg_panel"],
                         highlightbackground=THEME["border"],
                         highlightthickness=1)
        self.paned.add(right, minsize=210, width=230, stretch="never")
        self._build_settings_panel(right)

        # ── bottom: input bar ──
        self._build_input_bar()

        # ── status bar ──
        self._build_statusbar()

    # ── Toolbar ──────────────────────────────
    def _build_toolbar(self):
        bar = tk.Frame(self, bg=THEME["bg_panel"],
                       highlightbackground=THEME["border"],
                       highlightthickness=1)
        bar.pack(fill="x", padx=0, pady=0)

        inner = tk.Frame(bar, bg=THEME["bg_panel"])
        inner.pack(fill="x", padx=8, pady=6)

        # Title badge
        tk.Label(inner, text="⬡  SERIAL TERMINAL",
                 bg=THEME["bg_panel"], fg=THEME["accent"],
                 font=("Consolas", 11, "bold")).pack(side="left", padx=(0, 16))

        sep = tk.Frame(inner, bg=THEME["border"], width=1)
        sep.pack(side="left", fill="y", padx=(0, 12))

        # Port
        tk.Label(inner, text="PORT", bg=THEME["bg_panel"],
                 fg=THEME["text_dim"], font=THEME["font_ui"]).pack(side="left")
        self.port_var = tk.StringVar()
        self.port_cb = ttk.Combobox(inner, textvariable=self.port_var,
                                    state="readonly", width=20,
                                    font=THEME["font_mono"])
        self.port_cb.pack(side="left", padx=(4, 2))

        # Refresh ports button
        self.btn_refresh = tk.Button(inner, text="↻",
                                     bg=THEME["bg_button"], fg=THEME["text_dim"],
                                     font=("Consolas", 11), relief="flat",
                                     activebackground=THEME["border"],
                                     activeforeground=THEME["text"],
                                     cursor="hand2", bd=0, padx=4,
                                     command=self._refresh_ports)
        self.btn_refresh.pack(side="left", padx=(0, 12))

        # Baud
        tk.Label(inner, text="BAUD", bg=THEME["bg_panel"],
                 fg=THEME["text_dim"], font=THEME["font_ui"]).pack(side="left")
        self.baud_var = tk.StringVar(value=str(self.config.get("baudrate", 115200)))
        baud_options = ["1200","2400","4800","9600","19200","38400","57600",
                        "115200","230400","250000","460800","921600","1000000"]
        self.baud_cb = ttk.Combobox(inner, textvariable=self.baud_var,
                                    values=baud_options, width=9,
                                    font=THEME["font_mono"])
        self.baud_cb.pack(side="left", padx=(4, 12))

        sep2 = tk.Frame(inner, bg=THEME["border"], width=1)
        sep2.pack(side="left", fill="y", padx=(0, 12))

        # Connect / Disconnect
        self.btn_connect = tk.Button(
            inner, text="  Connect  ",
            bg=THEME["accent_green"], fg="#0d1117",
            font=THEME["font_ui_bold"], relief="flat",
            activebackground="#2ea043", activeforeground="#0d1117",
            cursor="hand2", bd=0, padx=10, pady=3,
            command=self._toggle_connection)
        self.btn_connect.pack(side="left", padx=(0, 6))

        # Clear button (right-aligned)
        self.btn_clear = tk.Button(
            inner, text="Clear",
            bg=THEME["bg_button"], fg=THEME["text_dim"],
            font=THEME["font_ui"], relief="flat",
            activebackground=THEME["border"],
            activeforeground=THEME["text"],
            cursor="hand2", bd=0, padx=8, pady=3,
            command=self._clear_terminal)
        self.btn_clear.pack(side="right")

        # Save log
        self.btn_save = tk.Button(
            inner, text="Save Log",
            bg=THEME["bg_button"], fg=THEME["text_dim"],
            font=THEME["font_ui"], relief="flat",
            activebackground=THEME["border"],
            activeforeground=THEME["text"],
            cursor="hand2", bd=0, padx=8, pady=3,
            command=self._save_log)
        self.btn_save.pack(side="right", padx=(0, 4))

    # ── Terminal ──────────────────────────────
    def _build_terminal(self, parent):
        parent.grid_rowconfigure(0, weight=1)
        parent.grid_columnconfigure(0, weight=1)

        self.terminal = tk.Text(
            parent,
            bg=THEME["bg"], fg=THEME["text"],
            font=THEME["font_mono"],
            insertbackground=THEME["accent"],
            selectbackground=THEME["accent"],
            relief="flat", bd=0,
            wrap="char",
            state="disabled",
            exportselection=True)
        self.terminal.grid(row=0, column=0, sticky="nsew", padx=(0, 0))

        sb = ttk.Scrollbar(parent, command=self.terminal.yview)
        sb.grid(row=0, column=1, sticky="ns")
        self.terminal.configure(yscrollcommand=sb.set)

        # Color tags
        self.terminal.tag_configure("rx",  foreground=THEME["text_rx"])
        self.terminal.tag_configure("tx",  foreground=THEME["text_tx"])
        self.terminal.tag_configure("sys", foreground=THEME["text_sys"])
        self.terminal.tag_configure("err", foreground=THEME["text_err"])
        self.terminal.tag_configure("ts",  foreground=THEME["text_dim"])
        self.terminal.tag_configure("dim", foreground=THEME["text_dim"])

    # ── Settings Panel ────────────────────────
    def _build_settings_panel(self, parent):
        pad = {"padx": 10, "pady": 3}

        tk.Label(parent, text="SETTINGS",
                 bg=THEME["bg_panel"], fg=THEME["accent"],
                 font=("Consolas", 9, "bold")).pack(anchor="w", padx=10, pady=(10, 6))

        ttk.Separator(parent, orient="horizontal").pack(fill="x", padx=8, pady=(0, 8))

        # ── Serial frame ──
        sf = ttk.LabelFrame(parent, text="Serial Config", padding=6)
        sf.pack(fill="x", padx=8, pady=(0, 8))

        rows = [
            ("Data Bits",  "bytesize", ["5","6","7","8"], str(self.config.get("bytesize", 8))),
            ("Parity",     "parity",   ["N","E","O","M","S"], self.config.get("parity", "N")),
            ("Stop Bits",  "stopbits", ["1","1.5","2"],    str(self.config.get("stopbits", 1))),
        ]
        self._serial_vars = {}
        for label, key, opts, default in rows:
            row = tk.Frame(sf, bg=THEME["bg_panel"])
            row.pack(fill="x", pady=2)
            tk.Label(row, text=label, bg=THEME["bg_panel"],
                     fg=THEME["text_dim"], width=9, anchor="w",
                     font=THEME["font_ui"]).pack(side="left")
            v = tk.StringVar(value=default)
            cb = ttk.Combobox(row, textvariable=v, values=opts,
                              state="readonly", width=6,
                              font=THEME["font_mono"])
            cb.pack(side="left")
            self._serial_vars[key] = v

        # Timeout
        row = tk.Frame(sf, bg=THEME["bg_panel"])
        row.pack(fill="x", pady=2)
        tk.Label(row, text="Timeout(s)", bg=THEME["bg_panel"],
                 fg=THEME["text_dim"], width=9, anchor="w",
                 font=THEME["font_ui"]).pack(side="left")
        self.timeout_var = tk.StringVar(value=str(self.config.get("timeout", 1)))
        ttk.Spinbox(row, textvariable=self.timeout_var,
                    from_=0, to=60, increment=0.5, width=6,
                    font=THEME["font_mono"]).pack(side="left")

        # Save config button
        tk.Button(sf, text="Save to config.json",
                  bg=THEME["bg_button"], fg=THEME["text_dim"],
                  font=THEME["font_ui"], relief="flat",
                  activebackground=THEME["border"],
                  activeforeground=THEME["text"],
                  cursor="hand2", bd=0, pady=3,
                  command=self._save_config).pack(fill="x", pady=(6, 2))

        ttk.Separator(parent, orient="horizontal").pack(fill="x", padx=8, pady=6)

        # ── Display frame ──
        df = ttk.LabelFrame(parent, text="Display", padding=6)
        df.pack(fill="x", padx=8, pady=(0, 8))

        modes = [("Auto",   "auto"), ("String", "string"), ("Hex", "hex")]
        for text, val in modes:
            tk.Radiobutton(df, text=text,
                           variable=self.display_mode_var, value=val,
                           bg=THEME["bg_panel"], fg=THEME["text"],
                           selectcolor=THEME["bg_input"],
                           activebackground=THEME["bg_panel"],
                           activeforeground=THEME["text"],
                           font=THEME["font_ui"]).pack(anchor="w")

        ttk.Checkbutton(df, text="Timestamps",
                        variable=self.timestamp_var).pack(anchor="w", pady=(4, 0))
        ttk.Checkbutton(df, text="Autoscroll",
                        variable=self.autoscroll_var).pack(anchor="w")
        ttk.Checkbutton(df, text="Local Echo",
                        variable=self.local_echo_var).pack(anchor="w")

        ttk.Separator(parent, orient="horizontal").pack(fill="x", padx=8, pady=6)

        # ── Line ending ──
        lf = ttk.LabelFrame(parent, text="Line Ending", padding=6)
        lf.pack(fill="x", padx=8, pady=(0, 8))
        endings = [("None", "NONE"), ("CR", "CR"), ("LF", "LF"), ("CR+LF", "CRLF")]
        for text, val in endings:
            tk.Radiobutton(lf, text=text,
                           variable=self.line_ending_var, value=val,
                           bg=THEME["bg_panel"], fg=THEME["text"],
                           selectcolor=THEME["bg_input"],
                           activebackground=THEME["bg_panel"],
                           activeforeground=THEME["text"],
                           font=THEME["font_ui"]).pack(anchor="w")

    # ── Input Bar ─────────────────────────────
    def _build_input_bar(self):
        bar = tk.Frame(self, bg=THEME["bg_panel"],
                       highlightbackground=THEME["border"],
                       highlightthickness=1)
        bar.pack(fill="x", padx=0, pady=0)

        inner = tk.Frame(bar, bg=THEME["bg_panel"])
        inner.pack(fill="x", padx=8, pady=6)

        tk.Label(inner, text="TX›", bg=THEME["bg_panel"],
                 fg=THEME["text_tx"], font=("Consolas", 10, "bold")).pack(side="left", padx=(0, 6))

        self.input_var = tk.StringVar()
        self.input_entry = tk.Entry(
            inner, textvariable=self.input_var,
            bg=THEME["bg_input"], fg=THEME["text"],
            insertbackground=THEME["accent"],
            relief="flat", bd=4,
            font=THEME["font_mono"],
            disabledbackground=THEME["bg"],
            disabledforeground=THEME["text_dim"])
        self.input_entry.pack(side="left", fill="x", expand=True, padx=(0, 6))
        self.input_entry.bind("<Return>", lambda e: self._send())
        self.input_entry.bind("<Up>",     lambda e: self._history_up())
        self.input_entry.bind("<Down>",   lambda e: self._history_down())

        self.btn_send = tk.Button(
            inner, text="Send",
            bg=THEME["accent"], fg="#0d1117",
            font=THEME["font_ui_bold"], relief="flat",
            activebackground="#388bfd", activeforeground="#0d1117",
            cursor="hand2", bd=0, padx=14, pady=3,
            state="disabled",
            command=self._send)
        self.btn_send.pack(side="left")

        self._tx_history = []
        self._tx_history_idx = -1

    # ── Status Bar ────────────────────────────
    def _build_statusbar(self):
        bar = tk.Frame(self, bg=THEME["bg"],
                       highlightbackground=THEME["border"],
                       highlightthickness=1)
        bar.pack(fill="x", side="bottom")

        self.status_indicator = tk.Label(bar, text="●",
                                         bg=THEME["bg"], fg=THEME["text_dim"],
                                         font=("Consolas", 9))
        self.status_indicator.pack(side="left", padx=(8, 2))

        self.status_label = tk.Label(bar, text="Disconnected",
                                     bg=THEME["bg"], fg=THEME["text_dim"],
                                     font=THEME["font_ui"], anchor="w")
        self.status_label.pack(side="left")

        self.rx_count_label = tk.Label(bar, text="RX: 0 B",
                                       bg=THEME["bg"], fg=THEME["text_dim"],
                                       font=THEME["font_ui"])
        self.rx_count_label.pack(side="right", padx=8)

        self.tx_count_label = tk.Label(bar, text="TX: 0 B",
                                       bg=THEME["bg"], fg=THEME["text_dim"],
                                       font=THEME["font_ui"])
        self.tx_count_label.pack(side="right", padx=0)

        self._rx_bytes = 0
        self._tx_bytes = 0

    # ─────────────────────────────────────────
    #  Port management
    # ─────────────────────────────────────────
    def _refresh_ports(self):
        ports = serial.tools.list_ports.comports()
        # Build "COM3 — USB Serial Device" display labels
        self._port_map: dict[str, str] = {}   # label → device name
        labels = []
        for p in ports:
            desc = p.description or "Unknown"
            label = f"{p.device} — {desc}"
            self._port_map[label] = p.device
            labels.append(label)

        self.port_cb["values"] = labels
        if labels and not self.port_var.get():
            self.port_var.set(labels[0])
        self._log_sys(
            f"Found {len(labels)} port(s): "
            + (", ".join(self._port_map.values()) if labels else "none")
        )

    # ─────────────────────────────────────────
    #  Connection
    # ─────────────────────────────────────────
    def _toggle_connection(self):
        if self.connected:
            self._disconnect()
        else:
            self._connect()

    def _connect(self):
        label = self.port_var.get().strip()
        if not label:
            messagebox.showwarning("No Port", "Please select a serial port.")
            return
        # Resolve display label → actual device name (e.g. "COM3 — ..." → "COM3")
        port = getattr(self, "_port_map", {}).get(label, label.split(" — ")[0])

        try:
            baud     = int(self.baud_var.get())
            bytesize = int(self._serial_vars["bytesize"].get())
            parity   = self._serial_vars["parity"].get()
            stopbits = float(self._serial_vars["stopbits"].get())
            timeout  = float(self.timeout_var.get())
        except ValueError as e:
            messagebox.showerror("Config Error", f"Invalid parameter: {e}")
            return

        try:
            self.ser = serial.Serial(
                port=port, baudrate=baud, bytesize=bytesize,
                parity=parity, stopbits=stopbits, timeout=timeout)
        except serial.SerialException as e:
            messagebox.showerror("Connection Failed",
                                 f"Cannot open {port}:\n{e}")
            return

        self.connected = True
        self._rx_bytes = 0
        self._tx_bytes = 0
        self._rx_buf = ""
        self._ansi_state = None
        self._update_counters()

        # update UI
        self.btn_connect.configure(text="  Disconnect  ",
                                   bg=THEME["accent_red"],
                                   activebackground="#da3633")
        self.btn_send.configure(state="normal")
        self.input_entry.configure(state="normal")
        self.input_entry.focus()

        self._set_status(f"Connected  {port} @ {baud} baud", ok=True)
        self._log_sys(f"Connected to {port}  [{baud},{bytesize},{parity},{stopbits}]")

        # start receiver thread (reused logic from original receive_data)
        self.rx_thread = threading.Thread(target=self._receive_loop, daemon=True)
        self.rx_thread.start()

    def _disconnect(self):
        self.connected = False
        if self.ser and self.ser.is_open:
            self.ser.close()
        self.ser = None

        self.btn_connect.configure(text="  Connect  ",
                                   bg=THEME["accent_green"],
                                   activebackground="#2ea043")
        self.btn_send.configure(state="disabled")
        self._set_status("Disconnected", ok=False)
        self._log_sys("Disconnected.")

    # ─────────────────────────────────────────
    #  RX thread  (reused logic from original)
    # ─────────────────────────────────────────
    def _receive_loop(self):
        """Background thread — mirrors original receive_data() logic."""
        mode = self.display_mode_var.get()
        errors = 'replace' if mode == 'string' else 'strict'
        decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)

        while self.connected and self.ser and self.ser.is_open:
            try:
                # Sử dụng read(1) làm lệnh chặn (blocking read) để không tốn CPU (tránh busy-wait).
                # Lệnh này sẽ chờ cho đến khi có ít nhất 1 byte được nhận hoặc hết timeout.
                data = self.ser.read(1)
                if not data:
                    continue  # Hết timeout mà không có dữ liệu, tiếp tục chờ
                
                # Gom thêm dữ liệu hiện có trong bộ đệm (nếu có)
                if self.ser.in_waiting > 0:
                    data += self.ser.read(self.ser.in_waiting)
                    
                self._rx_bytes += len(data)
                mode = self.display_mode_var.get()

                if mode == "hex":
                    text = data.hex(" ") + " "
                    self.after(0, self._append_rx, text)
                else:
                    # Cập nhật error mode nếu người dùng thay đổi cấu hình hiển thị động
                    errors = 'replace' if mode == 'string' else 'strict'
                    if decoder.errors != errors:
                        decoder = codecs.getincrementaldecoder('utf-8')(errors=errors)

                    # Sử dụng incremental decoder để ghép nối các mảnh UTF-8 bị chia cắt qua các gói
                    text = decoder.decode(data)

                    if text:
                        # ── Reassembly buffer ─────────────────────────────────
                        # Prepend any incomplete escape sequence saved from the
                        # previous read(), then check if this chunk itself ends
                        # with a new incomplete sequence and hold it back.
                        text = self._rx_buf + text
                        tail = _ANSI_TAIL_RE.search(text)
                        if tail:
                            self._rx_buf = tail.group(1)
                            text = text[:tail.start()]
                        else:
                            self._rx_buf = ""
                        # ─────────────────────────────────────────────────────

                        if text:
                            self.after(0, self._append_rx, text)

                self.after(0, self._update_counters)

            except UnicodeDecodeError:
                # auto mode strict decode failed — fall back to hex for this chunk
                decoder.reset()
                self._rx_buf = ""
                self.after(0, self._append_rx, f"\n[Raw]: {data.hex(' ')}\n")
                self.after(0, self._update_counters)
            except serial.SerialException as e:
                self.after(0, self._log_err, f"[Serial Error]: {e}")
                self.after(0, self._disconnect)
                break
            except Exception as e:
                self.after(0, self._log_err, f"[RX Error]: {e}")
                break

    # ─────────────────────────────────────────
    #  TX
    # ─────────────────────────────────────────
    def _send(self):
        if not self.connected or not self.ser:
            return
        text = self.input_var.get()
        if not text:
            return

        ending = self.line_ending_var.get()
        suffix = {"NONE": "", "CR": "\r", "LF": "\n", "CRLF": "\r\n"}.get(ending, "\r\n")
        payload = (text + suffix).encode("utf-8")

        try:
            self.ser.write(payload)
            self._tx_bytes += len(payload)
            self._update_counters()
            if self.local_echo_var.get():
                self._append_tx(text + "\n")
            self._log_tx(text)
        except serial.SerialException as e:
            self._log_err(f"[TX Error]: {e}")

        # history
        if not self._tx_history or self._tx_history[-1] != text:
            self._tx_history.append(text)
        self._tx_history_idx = -1
        self.input_var.set("")

    def _history_up(self):
        if not self._tx_history:
            return
        if self._tx_history_idx == -1:
            self._tx_history_idx = len(self._tx_history) - 1
        elif self._tx_history_idx > 0:
            self._tx_history_idx -= 1
        self.input_var.set(self._tx_history[self._tx_history_idx])

    def _history_down(self):
        if self._tx_history_idx == -1:
            return
        if self._tx_history_idx < len(self._tx_history) - 1:
            self._tx_history_idx += 1
            self.input_var.set(self._tx_history[self._tx_history_idx])
        else:
            self._tx_history_idx = -1
            self.input_var.set("")

    # ─────────────────────────────────────────
    #  Terminal helpers
    # ─────────────────────────────────────────
    def _append(self, text: str, tag: str):
        self.terminal.configure(state="normal")
        if self.timestamp_var.get() and tag in ("rx", "tx"):
            ts = datetime.now().strftime("%H:%M:%S.%f")[:-3]
            self.terminal.insert("end", f"[{ts}] ", "ts")
        self.terminal.insert("end", text, tag)
        if self.autoscroll_var.get():
            self.terminal.see("end")
        self.terminal.configure(state="disabled")

    def _append_rx(self, text: str):
        """
        Append received text to the terminal, honouring embedded ANSI SGR
        colour codes sent by the STM32 firmware.

        The ANSI colour state is preserved across calls (_ansi_state) so a
        colour set in one chunk stays active for the next chunk if the reset
        code hasn't arrived yet (common when bytes trickle in slowly).
        """
        segments = self._parse_ansi(text)
        self.terminal.configure(state="normal")
        for chunk, colour in segments:
            if not chunk:
                continue
            if self.timestamp_var.get():
                # Insert a timestamp at the start of each new line
                for i, line_part in enumerate(chunk.split("\n")):
                    if i > 0:
                        self.terminal.insert("end", "\n", "ts")
                    if i > 0 or self.terminal.index("end-1c") == "1.0":
                        ts = datetime.now().strftime("%H:%M:%S.%f")[:-3]
                        self.terminal.insert("end", f"[{ts}] ", "ts")
                    tag = self._ansi_tag(colour) if colour else "rx"
                    self.terminal.insert("end", line_part, tag)
            else:
                tag = self._ansi_tag(colour) if colour else "rx"
                self.terminal.insert("end", chunk, tag)
        if self.autoscroll_var.get():
            self.terminal.see("end")
        self.terminal.configure(state="disabled")

    def _parse_ansi(self, text: str) -> list[tuple[str, str | None]]:
        """
        Split *text* into (chunk, css_colour_or_None) pairs.

        Processes every CSI SGR sequence found in *text*, updates
        self._ansi_state so colour persists across successive read() calls,
        and strips the escape sequences from the returned chunks.
        """
        result: list[tuple[str, str | None]] = []
        pos = 0
        colour = self._ansi_state   # carry over colour from previous chunk

        for m in _ANSI_RE.finditer(text):
            # Text before this escape sequence belongs to the current colour
            if m.start() > pos:
                result.append((text[pos:m.start()], colour))

            # Parse the SGR parameter list (e.g. "1;32" → ["1", "32"])
            params = m.group(1).split(";") if m.group(1) else ["0"]
            for code in params:
                if code in ("0", ""):        # reset
                    colour = None
                elif code in _ANSI_COLOURS:  # known colour code
                    colour = _ANSI_COLOURS[code]
                # Bold (1), underline (4), etc. are ignored for now

            pos = m.end()

        # Remaining text after the last escape sequence
        if pos < len(text):
            result.append((text[pos:], colour))

        self._ansi_state = colour   # persist for next call
        return result

    def _ansi_tag(self, colour: str) -> str:
        """
        Return the name of a Tkinter Text tag configured with *colour* as its
        foreground.  Tags are created on first use and cached in _ansi_tags.
        """
        tag = f"ansi_{colour.lstrip('#')}"
        if tag not in self._ansi_tags:
            self.terminal.tag_configure(tag, foreground=colour)
            self._ansi_tags.add(tag)
        return tag

    def _append_tx(self, text: str):
        self._append(text, "tx")

    def _log_tx(self, text: str):
        self._append(f"› {text}\n", "dim")

    def _log_sys(self, text: str):
        self._append(f"[SYS] {text}\n", "sys")

    def _log_err(self, text: str):
        self._append(f"{text}\n", "err")

    def _clear_terminal(self):
        self.terminal.configure(state="normal")
        self.terminal.delete("1.0", "end")
        self.terminal.configure(state="disabled")

    # ─────────────────────────────────────────
    #  Status bar helpers
    # ─────────────────────────────────────────
    def _set_status(self, text: str, ok: bool):
        color = THEME["accent_green"] if ok else THEME["text_dim"]
        self.status_indicator.configure(fg=color)
        self.status_label.configure(text=text, fg=color)

    def _update_counters(self):
        self.rx_count_label.configure(text=f"RX: {self._fmt_bytes(self._rx_bytes)}")
        self.tx_count_label.configure(text=f"TX: {self._fmt_bytes(self._tx_bytes)}")

    @staticmethod
    def _fmt_bytes(n: int) -> str:
        if n < 1024:
            return f"{n} B"
        elif n < 1024 ** 2:
            return f"{n/1024:.1f} KB"
        return f"{n/1024**2:.1f} MB"

    # ─────────────────────────────────────────
    #  Config save
    # ─────────────────────────────────────────
    def _save_config(self):
        cfg = {
            "baudrate": int(self.baud_var.get()),
            "bytesize": int(self._serial_vars["bytesize"].get()),
            "parity":   self._serial_vars["parity"].get(),
            "stopbits": float(self._serial_vars["stopbits"].get()),
            "timeout":  float(self.timeout_var.get()),
        }
        try:
            write_config(self.config_path, cfg)
            self._log_sys(f"Config saved → {self.config_path}")
        except Exception as e:
            messagebox.showerror("Save Error", str(e))

    # ─────────────────────────────────────────
    #  Log export
    # ─────────────────────────────────────────

    # Map widget tag names → CSS hex colours (mirrors THEME definitions)
    _TAG_CSS: dict[str, str] = {
        "rx":  THEME["text_rx"],    # #79c0ff  incoming data
        "tx":  THEME["text_tx"],    # #56d364  outgoing data
        "sys": THEME["text_sys"],   # #e3b341  system messages
        "err": THEME["text_err"],   # #f85149  errors
        "ts":  THEME["text_dim"],   # #8b949e  timestamps
        "dim": THEME["text_dim"],   # #8b949e  TX echo prefix
    }

    def _save_log(self):
        path = filedialog.asksaveasfilename(
            defaultextension=".html",
            filetypes=[
                ("HTML log (coloured)", "*.html"),
                ("Plain text",          "*.txt"),
                ("All files",           "*.*"),
            ],
            title="Save terminal log")
        if not path:
            return

        if path.lower().endswith(".html"):
            self._export_html(path)
        else:
            self._export_txt(path)

        self._log_sys(f"Log saved → {path}")

    # ── Plain-text export ─────────────────────
    def _export_txt(self, path: str) -> None:
        content = self.terminal.get("1.0", "end")
        with open(path, "w", encoding="utf-8") as f:
            f.write(content)

    # ── HTML export ───────────────────────────
    def _export_html(self, path: str) -> None:
        """
        Walk terminal.dump() events to reconstruct colour-tagged content
        as an HTML file that renders exactly like the in-app terminal.

        terminal.dump() yields (key, value, index) tuples:
          key="text"   → raw text chunk
          key="tagon"  → a colour tag opens
          key="tagoff" → a colour tag closes
        Tags can nest, so we track a stack of currently-active tags and
        re-open the outer tag whenever an inner one closes.
        """
        import html as html_lib

        # Collect dump events (text + tag open/close)
        events = self.terminal.dump("1.0", "end", text=True, tag=True)

        tag_stack: list[str] = []   # currently open colour tags (innermost last)
        html_parts: list[str] = []

        def tag_colour(tag: str) -> str | None:
            """Query the widget for a tag's foreground colour (handles both
            static tags like 'rx'/'sys' and dynamic ANSI tags like
            'ansi_3fb950').  Returns None for uncoloured tags (sel, etc.)."""
            try:
                c = self.terminal.tag_cget(tag, "foreground")
                return c if c else None
            except tk.TclError:
                return None

        def current_colour() -> str | None:
            """Return the CSS colour of the innermost active tag, or None."""
            for tag in reversed(tag_stack):
                c = tag_colour(tag)
                if c:
                    return c
            return None

        prev_colour: str | None = None   # colour of the span currently being written

        def close_span() -> None:
            nonlocal prev_colour
            if prev_colour is not None:
                html_parts.append("</span>")
                prev_colour = None

        def open_span(colour: str) -> None:
            nonlocal prev_colour
            html_parts.append(f'<span style="color:{colour}">')
            prev_colour = colour

        def sync_span() -> None:
            """Ensure the open <span> matches the current active colour."""
            colour = current_colour()
            if colour == prev_colour:
                return
            close_span()
            if colour is not None:
                open_span(colour)

        for key, value, _index in events:
            if key == "tagon":
                tag_stack.append(value)
                sync_span()
            elif key == "tagoff":
                if value in tag_stack:
                    tag_stack.remove(value)
                sync_span()
            elif key == "text":
                # Strip the trailing phantom newline Tkinter appends
                if value == "\n" and _index == self.terminal.index("end-1c"):
                    continue
                sync_span()
                html_parts.append(html_lib.escape(value)
                                  .replace("\n", "<br>\n")
                                  .replace(" ", "&nbsp;"))

        close_span()   # close any still-open span at EOF

        body = "".join(html_parts)
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

        html_doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Serial Log — {timestamp}</title>
  <style>
    *, *::before, *::after {{ box-sizing: border-box; margin: 0; padding: 0; }}
    body {{
      background: {THEME["bg"]};
      color: {THEME["text"]};
      font-family: Consolas, "Courier New", monospace;
      font-size: 13px;
      line-height: 1.6;
      padding: 0;
    }}
    header {{
      background: {THEME["bg_panel"]};
      border-bottom: 1px solid {THEME["border"]};
      padding: 12px 20px;
      display: flex;
      align-items: center;
      gap: 16px;
      position: sticky;
      top: 0;
    }}
    header h1 {{
      font-family: Consolas, monospace;
      font-size: 13px;
      color: {THEME["accent"]};
      letter-spacing: 0.08em;
    }}
    header time {{
      font-size: 11px;
      color: {THEME["text_dim"]};
    }}
    .legend {{
      margin-left: auto;
      display: flex;
      gap: 14px;
      font-size: 11px;
    }}
    .legend span::before {{
      content: "●";
      margin-right: 4px;
    }}
    .rx   {{ color: {THEME["text_rx"]}; }}
    .tx   {{ color: {THEME["text_tx"]}; }}
    .sys  {{ color: {THEME["text_sys"]}; }}
    .err  {{ color: {THEME["text_err"]}; }}
    .dim  {{ color: {THEME["text_dim"]}; }}
    pre {{
      padding: 16px 20px;
      white-space: pre-wrap;
      word-break: break-all;
    }}
  </style>
</head>
<body>
  <header>
    <h1>⬡ SERIAL LOG</h1>
    <time>{timestamp}</time>
    <div class="legend">
      <span class="rx">RX</span>
      <span class="tx">TX</span>
      <span class="sys">SYS</span>
      <span class="err">ERR</span>
    </div>
  </header>
  <pre>{body}</pre>
</body>
</html>
"""
        with open(path, "w", encoding="utf-8") as f:
            f.write(html_doc)

    # ─────────────────────────────────────────
    #  Close
    # ─────────────────────────────────────────
    def _on_close(self):
        self._disconnect()
        self.destroy()


# ─────────────────────────────────────────────
#  Entry point
# ─────────────────────────────────────────────
if __name__ == "__main__":
    app = SerialGUI()
    app.mainloop()