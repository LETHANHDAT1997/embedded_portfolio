"""
tab_flash_firmware.py
=====================
Flash Firmware Tab for SecureFlash Utility — configures and flashes STM32 via OpenOCD.
"""

import tkinter as tk
from tkinter import messagebox, filedialog
import os
import subprocess
import threading
from gui_theme import (
    BG_PANEL, BG_CARD, BG_DARK, BG_INPUT,
    FG_PRIMARY, FG_MUTED, FG_SECONDARY,
    ACCENT_BLUE, ACCENT_GREEN, ACCENT_MAUVE, ACCENT_RED,
    FONT_UI, FONT_UI_BOLD, FONT_MONO_SM, FONT_MONO,
    PAD, PAD_SM,
    make_label, make_card, field_row,
)

def build_tab(app) -> tk.Frame:
    """Return the constructed Flash Firmware tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    # Title Banner
    app._section_header(f, "⚡ STM32 Flash utility via OpenOCD", ACCENT_BLUE).pack(fill="x", pady=(10, PAD))

    # Outer Grid Container
    grid = tk.Frame(f, bg=BG_PANEL)
    grid.pack(fill="both", expand=True, padx=PAD)

    # ────────────────────────────────────────────────────────────────────────
    # 1. FLASH CONFIGURATIONS CARD
    # ────────────────────────────────────────────────────────────────────────
    card_cfg_outer, card_cfg = make_card(grid, "OpenOCD Flash Configuration")
    card_cfg_outer.pack(fill="x", ipady=PAD_SM, pady=(0, PAD))

    cfg_body = tk.Frame(card_cfg, bg=BG_CARD, padx=PAD, pady=PAD)
    cfg_body.pack(fill="x")

    # Define StringVars with default settings
    script_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    default_fw = os.path.abspath(os.path.join(script_dir, "..", "build", "firmware.signed"))
    app.v_flash_fw = tk.StringVar(value=default_fw)
    
    app.v_flash_addr = tk.StringVar(value="0x08008000") # Default to application primary partition
    
    app.v_flash_openocd_bin = tk.StringVar(value="OpenCD/openocd-code/src/openocd")
    app.v_flash_openocd_tcl = tk.StringVar(value="OpenCD/openocd-code/tcl")
    
    app.v_flash_interface = tk.StringVar(value="interface/stlink.cfg")
    app.v_flash_target = tk.StringVar(value="target/stm32f4x.cfg")

    # Inputs layout
    field_row(cfg_body, "FIRMWARE_FILE", app.v_flash_fw, browse=True, is_file=True,
              file_types=[("All Firmware Files", "*.signed;*.bin;*.elf"), 
                          ("Signed Files", "*.signed"), 
                          ("Binary Files", "*.bin"), 
                          ("ELF Files", "*.elf"), 
                          ("All Files", "*.*")], bg=BG_CARD).pack(fill="x", pady=4)

    field_row(cfg_body, "TARGET_ADDRESS_HEX", app.v_flash_addr, browse=False, bg=BG_CARD).pack(fill="x", pady=4)
    make_label(cfg_body, "  💡 ELF files handle address automatically. BIN files require an address.",
               font=("Segoe UI", 8), fg=FG_MUTED, bg=BG_CARD).pack(anchor="w", padx=(155, 0), pady=(0, 6))

    field_row(cfg_body, "OPENOCD_BIN_PATH", app.v_flash_openocd_bin, browse=True, is_file=True, bg=BG_CARD).pack(fill="x", pady=4)
    field_row(cfg_body, "OPENOCD_TCL_DIR", app.v_flash_openocd_tcl, browse=True, is_file=False, bg=BG_CARD).pack(fill="x", pady=4)

    field_row(cfg_body, "INTERFACE_CONFIG", app.v_flash_interface, browse=False, bg=BG_CARD).pack(fill="x", pady=4)
    field_row(cfg_body, "TARGET_CONFIG", app.v_flash_target, browse=False, bg=BG_CARD).pack(fill="x", pady=4)

    btn_flash = tk.Button(
        cfg_body, text="  Flash Firmware via ST-Link  ",
        font=FONT_UI_BOLD, bg=ACCENT_BLUE, fg=BG_DARK,
        activebackground=ACCENT_BLUE, activeforeground=BG_DARK,
        relief="flat", bd=0, pady=10, cursor="hand2",
        command=lambda: flash_firmware_action(app)
    )
    btn_flash.pack(fill="x", pady=(15, 5))

    return tab


def flash_firmware_action(app):
    """Execute flash_stm32_openocd.sh script using subprocess in a background thread."""
    fw = app.v_flash_fw.get().strip()
    addr = app.v_flash_addr.get().strip()
    o_bin = app.v_flash_openocd_bin.get().strip()
    o_tcl = app.v_flash_openocd_tcl.get().strip()
    interface = app.v_flash_interface.get().strip()
    target = app.v_flash_target.get().strip()

    if not fw:
        messagebox.showerror("Error", "Please specify a firmware file to flash.")
        return
    
    # Validation: If BIN is chosen, address must be specified
    if fw.lower().endswith(".bin") and not addr:
        messagebox.showerror("Validation Error", "Đối với định dạng .bin, bắt buộc phải cung cấp địa chỉ nạp hex!")
        return

    script_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    flash_script = os.path.abspath(os.path.join(script_dir, "..", "enviroment", "Flash_Debug_Tools", "flash_stm32_openocd.sh"))

    if not os.path.exists(flash_script):
        messagebox.showerror("Error", f"Could not find flash script:\n{flash_script}")
        return

    app.status_var.set("Flashing firmware...")
    app.log(f"[INFO] Initializing Flash operation...")
    app.log(f"[INFO] Firmware: {fw}")
    if addr:
        app.log(f"[INFO] Address: {addr}")

    def run():
        # Build command: bash flash_script -f fw -b o_bin -s o_tcl -i interface -t target -a addr
        cmd = ["bash", flash_script, "-f", fw, "-b", o_bin, "-s", o_tcl, "-i", interface, "-t", target]
        if addr:
            cmd.extend(["-a", addr])
            
        try:
            # Run the process and read stdout line by line in real time
            app.log(f"[COMMAND] {' '.join(cmd)}")
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            
            # Read stdout line by line
            while True:
                line = proc.stdout.readline()
                if not line:
                    break
                app.log(line.rstrip())
                
            proc.wait()
            
            if proc.returncode == 0:
                app.status_var.set("✔ Flash successfully completed.")
                messagebox.showinfo("Success", "Firmware successfully flashed to target STM32!")
            else:
                app.status_var.set("✘ Flash failed.")
                messagebox.showerror("Error", "Flashing failed! Please check ST-Link connections and terminal logs.")
        except Exception as e:
            app.status_var.set(f"✘ Error: {e}")
            app.log(f"[EXCEPTION] {e}")
            messagebox.showerror("Exception", str(e))

    threading.Thread(target=run, daemon=True).start()
