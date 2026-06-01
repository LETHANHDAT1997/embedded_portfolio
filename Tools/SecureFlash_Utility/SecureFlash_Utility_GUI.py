#!/usr/bin/env python3
"""
SecureFlash_Utility_GUI.py
==========================
Secure Boot ECDSA P-256 Cryptography & OpenOCD Flash Utility.
Main entry point for the SecureFlash GUI.

Architecture
------------
    gui_theme.py           – colors, fonts, widgets helpers
    tab_security.py        – 🔑 Tab 1: P-256 Keygen & Firmware Signer
    tab_flash_firmware.py  – ⚡ Tab 2: OpenOCD Flasher Config & Runner
"""

import tkinter as tk
from tkinter import ttk, messagebox
import os
import sys

# Add current folder to path to make sure local imports work perfectly
sys.path.append(os.path.dirname(os.path.abspath(__file__)))

from gui_theme import (
    BG_DARK, BG_PANEL, BG_CARD, BG_INPUT,
    FG_PRIMARY, FG_MUTED, FG_SECONDARY,
    ACCENT_BLUE, ACCENT_MAUVE, ACCENT_GREEN, ACCENT_RED, BORDER_COLOR,
    FONT_UI, FONT_UI_BOLD, FONT_UI_TITLE, FONT_UI_H2, FONT_MONO_SM, FONT_MONO,
    PAD, PAD_SM,
    make_label, make_card,
)

import tab_security
import tab_flash_firmware

class SecureFlashUtilityApp(tk.Tk):

    def __init__(self):
        super().__init__()
        self.title("SecureFlash Utility Manager")
        self.configure(bg=BG_DARK)
        self.resizable(True, True)
        self.minsize(820, 800)

        self._build_ui()
        self._center_window(960, 580)
        
        self.status_var.set("SecureFlash Utility initialized. Ready.")

    def _build_ui(self):
        # ────────────────────────────────────────────────────────────────────
        # 1. TOP HEADER BAR
        # ────────────────────────────────────────────────────────────────────
        hdr = tk.Frame(self, bg=BG_PANEL, pady=12)
        hdr.pack(fill="x")
        make_label(hdr, "  🛡️  SecureFlash Utility Manager",
                   font=FONT_UI_TITLE, fg=ACCENT_MAUVE, bg=BG_PANEL).pack(side="left")
        make_label(hdr, " Secure Firmware By Encryption & Signed, Flash Firmware Utility ",
                   font=FONT_MONO_SM, fg=FG_MUTED, bg=BG_PANEL).pack(side="right", padx=PAD)
        tk.Frame(self, height=1, bg=BORDER_COLOR).pack(fill="x")

        # ────────────────────────────────────────────────────────────────────
        # 2. MAIN NOTEBOOK AREA (TABS)
        # ────────────────────────────────────────────────────────────────────
        # Configure tab styles
        style = ttk.Style(self)
        style.theme_use("default")
        style.configure("TNotebook", background=BG_DARK, borderwidth=0, tabmargins=0)
        style.configure("TNotebook.Tab",
                        background=BG_PANEL, foreground=FG_MUTED,
                        font=FONT_UI_BOLD, padding=[16, 6], borderwidth=0)
        style.map("TNotebook.Tab",
                  background=[("selected", BG_DARK)],
                  foreground=[("selected", ACCENT_BLUE)])
        
        # Styles for combobox
        style.configure("TCombobox",
                        fieldbackground=BG_INPUT, background=BG_INPUT,
                        foreground=FG_PRIMARY, selectbackground=ACCENT_BLUE,
                        arrowcolor=ACCENT_BLUE)
        style.map("TCombobox",
                  fieldbackground=[("readonly", BG_INPUT)],
                  foreground=[("readonly", FG_PRIMARY)])

        self.nb = ttk.Notebook(self)
        self.nb.pack(fill="both", expand=True, padx=PAD, pady=(PAD, 0))

        # Add tabs
        self.nb.add(tab_security.build_tab(self),        text="  🔑 Security (Keys & Signer)  ")
        self.nb.add(tab_flash_firmware.build_tab(self),  text="  ⚡ Flash Firmware (OpenOCD)  ")

        # Status Bar
        self.status_var = tk.StringVar(value="Ready.")
        sb = tk.Frame(self, bg=BG_PANEL, pady=4)
        sb.pack(fill="x", side="bottom", pady=(PAD, 0))
        tk.Frame(sb, height=1, bg=BORDER_COLOR).pack(fill="x")
        make_label(sb, "", fg=FG_MUTED, bg=BG_PANEL,
                   textvariable=self.status_var,
                   font=FONT_MONO_SM).pack(side="left", padx=PAD)

    # ── Scrollable Tab Helper ────────────────────────────────────────────────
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
        
        # Mousewheel binding
        def _on_mousewheel(event):
            canvas.yview_scroll(int(-1 * (event.delta / 120)), "units")
        
        canvas.bind_all("<MouseWheel>", _on_mousewheel)
        return frame

    def _section_header(self, parent, text, color=ACCENT_BLUE):
        """Colored section title with a horizontal rule to its right."""
        row = tk.Frame(parent, bg=BG_PANEL)
        make_label(row, text, font=FONT_UI_H2, fg=color,
                   bg=BG_PANEL).pack(side="left", padx=PAD)
        tk.Frame(row, height=1, bg=BORDER_COLOR).pack(
            side="left", fill="x", expand=True, padx=(0, PAD))
        return row

    # ── Logging Functions ───────────────────────────────────────────────────
    def log(self, message: str):
        """Print log message to standard output terminal."""
        print(message)

    # ── Geometry and Helpers ────────────────────────────────────────────────
    def _center_window(self, w, h):
        self.update_idletasks()
        sw = self.winfo_screenwidth()
        sh = self.winfo_screenheight()
        self.geometry(f"{w}x{h}+{(sw - w) // 2}+{(sh - h) // 2}")


if __name__ == "__main__":
    app = SecureFlashUtilityApp()
    app.mainloop()
