"""
gui_theme.py
============
Shared theme constants and reusable widget helpers for SecureFlash Utility.
"""

import tkinter as tk
from tkinter import ttk, filedialog

# ─────────────────────────── Colour Palette ─────────────────────────────────

BG_DARK        = "#1e1e2e"
BG_PANEL       = "#2a2a3e"
BG_CARD        = "#313147"
BG_INPUT       = "#252538"
FG_PRIMARY     = "#cdd6f4"
FG_SECONDARY   = "#a6adc8"
FG_MUTED       = "#6c7086"
ACCENT_BLUE    = "#89b4fa"
ACCENT_GREEN   = "#a6e3a1"
ACCENT_RED     = "#f38ba8"
ACCENT_YELLOW  = "#f9e2af"
ACCENT_MAUVE   = "#cba6f7"
BORDER_COLOR   = "#45475a"

# ─────────────────────────── Typography ─────────────────────────────────────

FONT_MONO      = ("Consolas", 10)
FONT_MONO_SM   = ("Consolas", 9)
FONT_UI        = ("Segoe UI", 10)
FONT_UI_BOLD   = ("Segoe UI", 10, "bold")
FONT_UI_TITLE  = ("Segoe UI", 13, "bold")
FONT_UI_H2     = ("Segoe UI", 11, "bold")

# ─────────────────────────── Spacing ────────────────────────────────────────

PAD    = 12
PAD_SM = 6


# ─────────────────────────── Helper Widgets ─────────────────────────────────

def make_label(parent, text, font=None, fg=FG_PRIMARY, bg=BG_PANEL, **kw):
    return tk.Label(parent, text=text, font=font or FONT_UI,
                    fg=fg, bg=bg, **kw)


def make_entry(parent, textvariable, width=36, **kw):
    return tk.Entry(
        parent, textvariable=textvariable, width=width,
        font=FONT_MONO, bg=BG_INPUT, fg=FG_PRIMARY,
        insertbackground=FG_PRIMARY, relief="flat",
        bd=0, highlightthickness=1,
        highlightcolor=ACCENT_BLUE,
        highlightbackground=BORDER_COLOR, **kw,
    )


def make_toggle(parent, text, variable, desc="", bg=BG_CARD):
    """A styled ON/OFF checkbutton row."""
    row = tk.Frame(parent, bg=bg)
    row.columnconfigure(0, weight=1)

    def _refresh(*_):
        try:
            val = variable.get()
        except Exception:
            val = False

        if val:
            cb.config(fg=ACCENT_GREEN,
                      text=f"  ● {text}",
                      highlightbackground=ACCENT_GREEN,
                      highlightthickness=1)
        else:
            cb.config(fg=FG_MUTED,
                      text=f"  ○ {text}",
                      highlightbackground=BORDER_COLOR,
                      highlightthickness=1)

    cb = tk.Checkbutton(
        row, text=text, variable=variable,
        font=FONT_MONO, fg=FG_PRIMARY, bg=bg,
        activebackground=bg, activeforeground=ACCENT_BLUE,
        selectcolor=BG_INPUT,
        relief="flat", bd=0,
        indicatoron=False,
        cursor="hand2",
        command=_refresh,
    )

    variable.trace_add("write", _refresh)
    _refresh()  # set initial visual state

    cb.grid(row=0, column=0, sticky="w", padx=(PAD_SM, 0), pady=3)

    if desc:
        make_label(row, desc, fg=FG_MUTED, font=("Segoe UI", 8),
                   bg=bg).grid(row=1, column=0, sticky="w",
                                padx=(PAD + 18, 0))
    return row


def make_separator(parent, bg=BG_PANEL):
    return tk.Frame(parent, height=1, bg=BORDER_COLOR)


def make_card(parent, title=None, bg=BG_CARD):
    """A bordered card frame with an optional coloured title header."""
    outer = tk.Frame(parent, bg=BORDER_COLOR, padx=1, pady=1)
    inner = tk.Frame(outer, bg=bg)
    inner.pack(fill="both", expand=True)
    if title:
        hdr = tk.Frame(inner, bg=BG_INPUT)
        hdr.pack(fill="x")
        make_label(hdr, f"  {title}", font=FONT_UI_BOLD,
                   fg=ACCENT_MAUVE, bg=BG_INPUT).pack(anchor="w", pady=PAD_SM)
        tk.Frame(inner, height=1, bg=BORDER_COLOR).pack(fill="x")
    return outer, inner


def field_row(parent, label, var, browse=False, is_file=False, file_types=None, bg=BG_CARD, width=36):
    """Label + entry row, with an optional browse button (file or directory)."""
    row = tk.Frame(parent, bg=bg)
    make_label(row, label, fg=FG_SECONDARY, bg=bg,
               font=FONT_MONO_SM, width=22, anchor="w").pack(side="left")
    entry = make_entry(row, var, width=width)
    entry.pack(side="left", padx=(0, PAD_SM))
    if browse:
        def _pick():
            if is_file:
                chosen = filedialog.askopenfilename(filetypes=file_types)
            else:
                chosen = filedialog.askdirectory()
            if chosen:
                var.set(chosen)
        tk.Button(row, text="…", font=FONT_UI, bg=BG_INPUT, fg=FG_PRIMARY,
                  activebackground=ACCENT_BLUE, activeforeground=BG_DARK,
                  relief="flat", bd=0, padx=6, cursor="hand2",
                  command=_pick).pack(side="left")
    return row


def dropdown_row(parent, label, var, options, bg=BG_CARD):
    """Label + read-only combobox row."""
    row = tk.Frame(parent, bg=bg)
    make_label(row, label, fg=FG_SECONDARY, bg=bg,
               font=FONT_MONO_SM, width=22, anchor="w").pack(side="left")
    ttk.Combobox(row, textvariable=var, values=options,
                 font=FONT_MONO, state="readonly", width=28).pack(side="left")
    return row
