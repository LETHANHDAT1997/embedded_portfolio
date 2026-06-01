"""
GUI_Generate.py
===============
CMake Project Config Generator  –  main entry point.

Architecture
------------
    gui_theme.py          – colour palette, fonts, shared widget helpers
    cmake_generator.py    – pure CMake-file generation logic (no Tkinter)

    tab_main.py           – 🏠 Main / landing tab
    tab_application.py    – Application layer tab
    tab_platform.py       – Platform layer tab
    tab_system_startup.py – System Startup layer tab
    tab_devices.py        – Devices layer tab
    tab_middlewares.py    – Middlewares layer tab
    tab_services.py       – Services layer tab
    tab_libraries.py      – Libraries layer tab

To exclude a tab from the build, comment out its nb.add() line
in CMakeConfigApp._build_ui() and its corresponding _init_vars block.
"""

import tkinter as tk
from tkinter import ttk, filedialog, messagebox
import os
import subprocess
import threading

from gui_theme import (
    BG_DARK, BG_PANEL, BG_INPUT,
    FG_PRIMARY, FG_MUTED,
    ACCENT_BLUE, ACCENT_MAUVE, ACCENT_GREEN, ACCENT_RED,
    BORDER_COLOR,
    FONT_UI, FONT_UI_BOLD, FONT_UI_H2, FONT_UI_TITLE, FONT_MONO_SM,
    PAD,
    make_label,
)
from cmake_generator import generate_cmake, parse_cmake_config

# ── Tab modules – comment out any line to exclude that tab ──────────────────
import tab_main
import tab_application
import tab_platform
import tab_system_startup
import tab_devices
import tab_middlewares
import tab_services
import tab_libraries
# ────────────────────────────────────────────────────────────────────────────


class CMakeConfigApp(tk.Tk):

    def __init__(self):
        super().__init__()
        self.title("Project Config Generator")
        self.configure(bg=BG_DARK)
        self.resizable(True, True)
        self.minsize(780, 580)

        self.build_process = None
        self.is_building = False

        self._init_vars()
        self._build_ui()
        self._center_window(900, 660)

    # ── Variable Initialisation ──────────────────────────────────────────────

    def _init_vars(self):
        # ── Project / Main ──────────────────────────────────────────────────
        self.v_project_name   = tk.StringVar(value="MyCProject")
        self.v_build_type     = tk.StringVar(value="Release")
        script_dir = os.path.dirname(os.path.abspath(__file__))
        default_path = os.path.abspath(os.path.join(script_dir, "..", "..", "..", "enviroment", "cmake_config"))
        self.v_output_dir = tk.StringVar(value=default_path)

        # ── Application ─────────────────────────────────────────────────────
        self.v_app_lib_name   = tk.StringVar(value="Lib_Application")
        self.v_app_lib_dir    = tk.StringVar(value="${CMAKE_SOURCE_DIR}/application")
        self.v_app_name       = tk.StringVar(value="FreeRTOS_Test")

        # ── Platform ────────────────────────────────────────────────────────
        self.v_plat_lib_name  = tk.StringVar(value="Lib_Platform")
        self.v_plat_lib_dir   = tk.StringVar(value="${CMAKE_SOURCE_DIR}/platform")
        self.v_use_freertos   = tk.BooleanVar(value=True)
        self.v_platform_drv   = tk.StringVar(value="USE_HAL_DRIVER")
        self.v_mcu_family     = tk.StringVar(value="STM32F446xx")

        # ── System Startup ───────────────────────────────────────────────────
        self.v_ss_lib_name    = tk.StringVar(value="Lib_System_Startup")
        self.v_ss_lib_dir     = tk.StringVar(value="${CMAKE_SOURCE_DIR}/system_startup")
        self.v_use_serial_log = tk.BooleanVar(value=True)
        self.v_ram_origin     = tk.StringVar(value="0x20000000")
        self.v_ram_length     = tk.StringVar(value="128K")
        self.v_min_heap_size  = tk.StringVar(value="0x800")
        self.v_min_stack_size = tk.StringVar(value="0x800")
        self.v_flash_origin   = tk.StringVar(value="0x08020200")
        self.v_flash_length   = tk.StringVar(value="128K - 0x200")

        # ── Devices ─────────────────────────────────────────────────────────
        self.v_dev_lib_name   = tk.StringVar(value="Lib_Devices")
        self.v_dev_lib_dir    = tk.StringVar(value="${CMAKE_SOURCE_DIR}/devices")
        self.v_use_dht22      = tk.BooleanVar(value=True)
        self.v_use_hmc5883l   = tk.BooleanVar(value=True)
        self.v_use_mpu6050    = tk.BooleanVar(value=True)
        self.v_use_qmc5883l   = tk.BooleanVar(value=True)
        self.v_use_rc522      = tk.BooleanVar(value=True)
        self.v_use_rf24l01    = tk.BooleanVar(value=True)
        self.v_use_sdcard_dev = tk.BooleanVar(value=True)
        self.v_use_usb_host_dev = tk.BooleanVar(value=True)

        # ── Middlewares ──────────────────────────────────────────────────────
        self.v_mw_lib_name    = tk.StringVar(value="Lib_Middleware")
        self.v_mw_lib_dir     = tk.StringVar(value="${CMAKE_SOURCE_DIR}/middlewares")
        self.v_use_mcuboot    = tk.BooleanVar(value=True)
        self.v_use_tinycrypt  = tk.BooleanVar(value=False)
        self.v_use_fatfs      = tk.BooleanVar(value=True)
        self.v_use_microrl    = tk.BooleanVar(value=True)

        # ── Services ────────────────────────────────────────────────────────
        self.v_svc_lib_name   = tk.StringVar(value="Lib_Services")
        self.v_svc_lib_dir    = tk.StringVar(value="${CMAKE_SOURCE_DIR}/services")
        self.v_use_orient     = tk.BooleanVar(value=True)
        self.v_use_radio      = tk.BooleanVar(value=False)
        self.v_use_rfid       = tk.BooleanVar(value=True)
        self.v_use_sdcard     = tk.BooleanVar(value=True)
        self.v_use_usb        = tk.BooleanVar(value=True)
        self.v_use_sha256_ecdsa_p256_aes_128_ccm = tk.BooleanVar(value=True)

        # ── Libraries ───────────────────────────────────────────────────────
        self.v_lib_lib_name   = tk.StringVar(value="Lib_Libraries")
        self.v_lib_lib_dir    = tk.StringVar(value="${CMAKE_SOURCE_DIR}/libraries")
        self.v_use_kalman     = tk.BooleanVar(value=True)
        self.v_use_madgwick   = tk.BooleanVar(value=True)
        self.v_use_pid        = tk.BooleanVar(value=True)
        self.v_use_math_util  = tk.BooleanVar(value=True)
        self.v_use_ring_buf   = tk.BooleanVar(value=True)
        self.v_use_elapsed    = tk.BooleanVar(value=False)

        # ── Load existing config if available ───────────────────────────────
        self._load_existing_config()

    def _load_existing_config(self):
        out_path = os.path.join(self.v_output_dir.get(), "build_config.cmake")
        parsed = parse_cmake_config(out_path)
        if not parsed:
            return

        var_map = self._get_var_map()
        for k, v in var_map.items():
            if k in parsed:
                val = parsed[k]
                if isinstance(v, tk.BooleanVar):
                    v.set(val.upper() == "ON")
                else:
                    v.set(val)

    # ── UI Construction ──────────────────────────────────────────────────────

    def _build_ui(self):
        # Header bar
        hdr = tk.Frame(self, bg=BG_PANEL, pady=10)
        hdr.pack(fill="x")
        make_label(hdr, "  ⚙  Template Config Generator Tools",
                   font=FONT_UI_TITLE, fg=ACCENT_MAUVE, bg=BG_PANEL).pack(side="left")
        make_label(hdr, "Creating Build File For Projects",
                   font=FONT_MONO_SM, fg=FG_MUTED, bg=BG_PANEL).pack(side="right", padx=PAD)
        tk.Frame(self, height=1, bg=BORDER_COLOR).pack(fill="x")

        # Notebook style
        style = ttk.Style(self)
        style.theme_use("default")
        style.configure("TNotebook",
                        background=BG_DARK, borderwidth=0, tabmargins=0)
        style.configure("TNotebook.Tab",
                        background=BG_PANEL, foreground=FG_MUTED,
                        font=FONT_UI_BOLD, padding=[14, 6], borderwidth=0)
        style.map("TNotebook.Tab",
                  background=[("selected", BG_DARK)],
                  foreground=[("selected", ACCENT_BLUE)])
        style.configure("TCombobox",
                        fieldbackground=BG_INPUT, background=BG_INPUT,
                        foreground=FG_PRIMARY, selectbackground=ACCENT_BLUE,
                        arrowcolor=ACCENT_BLUE)
        style.map("TCombobox",
                  fieldbackground=[("readonly", BG_INPUT)],
                  foreground=[("readonly", FG_PRIMARY)],
                  selectbackground=[("readonly", ACCENT_BLUE)],
                  selectforeground=[("readonly", BG_DARK)])

        self.nb = ttk.Notebook(self)
        self.nb.pack(fill="both", expand=True)

        # ── Tab registration ─────────────────────────────────────────────────
        # To exclude a tab, comment out its nb.add() line below.
        # Remember to also comment out its _init_vars block if the
        # generate_cmake() call references those variables.
        self.nb.add(tab_main.build_tab(self),              text="  🏠 Main  ")
        self.nb.add(tab_application.build_tab(self),       text="  Application  ")
        self.nb.add(tab_platform.build_tab(self),          text="  Platform  ")
        self.nb.add(tab_system_startup.build_tab(self),    text="  System Startup  ")
        self.nb.add(tab_devices.build_tab(self),           text="  Devices  ")
        self.nb.add(tab_middlewares.build_tab(self),       text="  Middlewares  ")
        self.nb.add(tab_services.build_tab(self),          text="  Services  ")
        self.nb.add(tab_libraries.build_tab(self),         text="  Libraries  ")

        # Status bar
        self.status_var = tk.StringVar(value="Ready.")
        sb = tk.Frame(self, bg=BG_PANEL, pady=4)
        sb.pack(fill="x", side="bottom")
        tk.Frame(sb, height=1, bg=BORDER_COLOR).pack(fill="x")
        make_label(sb, "", fg=FG_MUTED, bg=BG_PANEL,
                   textvariable=self.status_var,
                   font=FONT_MONO_SM).pack(side="left", padx=PAD)

    # ── Shared helpers used by tab modules ───────────────────────────────────

    def _scrollable(self, parent):
        """Wrap a tab frame in a canvas + scrollbar for vertical overflow."""
        canvas = tk.Canvas(parent, bg=BG_PANEL, highlightthickness=0, bd=0)
        vsb = tk.Scrollbar(parent, orient="vertical", command=canvas.yview)
        canvas.configure(yscrollcommand=vsb.set)
        vsb.pack(side="right", fill="y")
        canvas.pack(side="left", fill="both", expand=True)
        frame = tk.Frame(canvas, bg=BG_PANEL)
        win_id = canvas.create_window((0, 0), window=frame, anchor="nw")

        canvas.bind("<Configure>",
                    lambda e: canvas.itemconfig(win_id, width=e.width))
        frame.bind("<Configure>",
                   lambda e: canvas.configure(scrollregion=canvas.bbox("all")))
        canvas.bind_all("<MouseWheel>",
                        lambda e: canvas.yview_scroll(int(-1 * (e.delta / 120)), "units"))
        return frame

    def _section_header(self, parent, text, color=ACCENT_BLUE):
        """Coloured section title with a horizontal rule to its right."""
        row = tk.Frame(parent, bg=BG_PANEL)
        make_label(row, text, font=FONT_UI_H2, fg=color,
                   bg=BG_PANEL).pack(side="left", padx=PAD)
        tk.Frame(row, height=1, bg=BORDER_COLOR).pack(
            side="left", fill="x", expand=True, padx=(0, PAD))
        return row

    # ── Actions ──────────────────────────────────────────────────────────────

    def _pick_output_dir(self):
        chosen = filedialog.askdirectory(title="Select output directory")
        if chosen:
            self.v_output_dir.set(chosen)
            self._load_existing_config()

    def _get_var_map(self) -> dict:
        """Return a mapping of CMake variable names to their tk.Variable objects."""
        return {
            # Project
            "PROJECT_NAME":            self.v_project_name,
            "CMAKE_BUILD_TYPE":        self.v_build_type,
            # Application
            "LIB_APPLICATION_NAME":    self.v_app_lib_name,
            "LIB_APPLICATION_DIR":     self.v_app_lib_dir,
            "USE_APPLICATION":         self.v_app_name,
            # Platform
            "LIB_PLATFORM_NAME":       self.v_plat_lib_name,
            "LIB_PLATFORM_DIR":        self.v_plat_lib_dir,
            "USE_FREERTOS":            self.v_use_freertos,
            "PLATFORM_DRIVER":         self.v_platform_drv,
            "MCU_FAMILY":              self.v_mcu_family,
            # System Startup
            "LIB_SYSTEM_STARTUP_NAME": self.v_ss_lib_name,
            "LIB_SYSTEM_STARTUP_DIR":  self.v_ss_lib_dir,
            "USE_SERIAL_LOG":          self.v_use_serial_log,
            "RAM_ORIGIN":              self.v_ram_origin,
            "RAM_LENGTH":              self.v_ram_length,
            "MIN_HEAP_SIZE":           self.v_min_heap_size,
            "MIN_STACK_SIZE":          self.v_min_stack_size,
            "FLASH_ORIGIN":            self.v_flash_origin,
            "FLASH_LENGTH":            self.v_flash_length,
            # Devices
            "LIB_DEVICES_NAME":        self.v_dev_lib_name,
            "LIB_DEVICES_DIR":         self.v_dev_lib_dir,
            "USE_DHT22":               self.v_use_dht22,
            "USE_HMC5883L":            self.v_use_hmc5883l,
            "USE_MPU6050":             self.v_use_mpu6050,
            "USE_QMC5883L":            self.v_use_qmc5883l,
            "USE_RC522":               self.v_use_rc522,
            "USE_RF24L01":             self.v_use_rf24l01,
            "USE_SDCARD_DEV":          self.v_use_sdcard_dev,
            "USE_USB_HOST_DEV":        self.v_use_usb_host_dev,
            # Middlewares
            "LIB_MIDDLEWARES_NAME":    self.v_mw_lib_name,
            "LIB_MIDDLEWARES_DIR":     self.v_mw_lib_dir,
            "USE_MCUBOOT":             self.v_use_mcuboot,
            "USE_TINYCRYPT":           self.v_use_tinycrypt,
            "USE_FATFS":               self.v_use_fatfs,
            "USE_MICRORL":             self.v_use_microrl,
            # Services
            "LIB_SERVICES_NAME":       self.v_svc_lib_name,
            "LIB_SERVICES_DIR":        self.v_svc_lib_dir,
            "USE_ORIENTATION_SENSOR":  self.v_use_orient,
            "USE_RADIO":               self.v_use_radio,
            "USE_RFID":                self.v_use_rfid,
            "USE_SD_CARD":             self.v_use_sdcard,
            "USE_USB_DRIVE":           self.v_use_usb,
            "USE_SHA256_ECDSA_P256_AES_128_CCM":   self.v_use_sha256_ecdsa_p256_aes_128_ccm,
            # Libraries
            "LIB_LIBRARIES_NAME":      self.v_lib_lib_name,
            "LIB_LIBRARIES_DIR":       self.v_lib_lib_dir,
            "USE_KALMAN_FILTER":       self.v_use_kalman,
            "USE_MADGWICK_FILTER":     self.v_use_madgwick,
            "USE_PID":                 self.v_use_pid,
            "USE_MATH_ULTILITY":       self.v_use_math_util,
            "USE_RING_BUFFER":         self.v_use_ring_buf,
            "USE_ELAPSED_TIME":        self.v_use_elapsed,
        }

    def _collect(self) -> dict:
        """Gather all widget values into a plain dict for the generator."""
        return {k: v.get() for k, v in self._get_var_map().items()}

    def _on_generate(self):
        cfg     = self._collect()
        out_dir = self.v_output_dir.get()

        if not cfg["PROJECT_NAME"].strip():
            messagebox.showerror("Validation Error", "PROJECT_NAME cannot be empty.")
            return
        if not os.path.isdir(out_dir):
            messagebox.showerror("Validation Error",
                                 f"Output directory does not exist:\n{out_dir}")
            return

        try:
            generate_cmake(cfg, out_dir)
            out_path = os.path.join(out_dir, "build_config.cmake")
            self.status_var.set(f"✔  Generated → {out_path}")
            messagebox.showinfo("Done",
                                f"build_config.cmake written to:\n{out_path}")
        except Exception as exc:
            messagebox.showerror("Generation Error", str(exc))
            self.status_var.set(f"✘  Error: {exc}")

    def _on_toggle_build(self):
        if self.is_building:
            self._stop_build()
        else:
            self._start_build()

    def _start_build(self):
        self.is_building = True
        self.v_build_btn_text.set("  Stop Build  ")
        self.btn_generate.config(state="disabled")
        self.lbl_tip.config(text="Building...", fg=FG_MUTED)
        
        def run_build():
            script_dir = os.path.dirname(os.path.abspath(__file__))
            root_dir = os.path.abspath(os.path.join(script_dir, "..", "..", ".."))
            script_ext = ".bat" if os.name == "nt" else ".sh"
            script_path = os.path.join(root_dir, f"Build_and_Run{script_ext}")
            
            try:
                # Bỏ pipe stdout/stderr để CMake/GCC nhận diện được Terminal và giữ lại màu sắc nguyên bản
                self.build_process = subprocess.Popen(
                    [script_path], cwd=root_dir
                )
                self.build_process.wait()
                ret_code = self.build_process.returncode
            except Exception as e:
                ret_code = -1
                print(e)
            
            self.after(0, self._build_finished, ret_code)
            
        threading.Thread(target=run_build, daemon=True).start()

    def _stop_build(self):
        if self.build_process:
            try:
                if os.name == 'nt':
                    subprocess.call(['taskkill', '/F', '/T', '/PID', str(self.build_process.pid)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                else:
                    self.build_process.terminate()
            except Exception:
                pass
            self.build_process = None
        
        self.is_building = False
        self.v_build_btn_text.set("  Build Project  ")
        self.btn_generate.config(state="normal")
        self.lbl_tip.config(text="Build Stopped", fg=FG_MUTED)

    def _build_finished(self, ret_code):
        if not self.is_building:
            return  # Was stopped manually
            
        self.is_building = False
        self.v_build_btn_text.set("  Build Project  ")
        self.btn_generate.config(state="normal")
        self.build_process = None
        
        if ret_code == 0:
            self.lbl_tip.config(text=" Build Successfully !", fg=ACCENT_GREEN, font=FONT_UI_BOLD)
        else:
            self.lbl_tip.config(text="Build Failed", fg=ACCENT_RED, font=FONT_UI_BOLD)

    def _center_window(self, w, h):
        self.update_idletasks()
        sw = self.winfo_screenwidth()
        sh = self.winfo_screenheight()
        self.geometry(f"{w}x{h}+{(sw - w) // 2}+{(sh - h) // 2}")


# ─────────────────────────── Entry Point ────────────────────────────────────

if __name__ == "__main__":
    app = CMakeConfigApp()
    app.mainloop()
