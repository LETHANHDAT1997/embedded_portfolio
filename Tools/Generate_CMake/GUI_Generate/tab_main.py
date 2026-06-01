"""
tab_main.py
===========
Main / landing tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
        Build the tab contents and return the frame to be added to the
        notebook.  *app* is the CMakeConfigApp instance, providing access
        to all shared tk variables and helper methods.
"""

import tkinter as tk
from tkinter import ttk
from gui_theme import (
    BG_PANEL, BG_CARD, BG_DARK,
    FG_MUTED,
    ACCENT_BLUE, ACCENT_GREEN, ACCENT_MAUVE,
    FONT_UI, FONT_UI_TITLE, FONT_MONO_SM,
    PAD, PAD_SM,
    make_label, make_entry, make_card, field_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Main tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)

    # Centred column
    centre = tk.Frame(tab, bg=BG_PANEL)
    centre.place(relx=0.5, rely=0.5, anchor="center")

    # Banner
    make_label(centre, "Template Config Generator",
               font=("Segoe UI", 18, "bold"), fg=ACCENT_MAUVE,
               bg=BG_PANEL).pack(pady=(0, 4))
    make_label(centre, "Fill in each layer tab, then click Generate.",
               font=FONT_UI, fg=FG_MUTED, bg=BG_PANEL).pack(pady=(0, PAD * 2))

    # Project info card
    card_outer, card = make_card(centre, "Project Information")
    card_outer.pack(fill="x", ipadx=PAD, ipady=PAD, pady=(0, PAD))

    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD)
    body.pack(fill="x")

    field_row(body, "PROJECT_NAME", app.v_project_name, bg=BG_CARD).pack(
        fill="x", pady=4)

    # Build type row
    row_bt = tk.Frame(body, bg=BG_CARD)
    make_label(row_bt, "BUILD_TYPE", fg=ACCENT_BLUE, bg=BG_CARD,
               font=FONT_MONO_SM, width=22, anchor="w").pack(side="left")
    cb = ttk.Combobox(row_bt, textvariable=app.v_build_type, values=["Release", "Debug"],
                      state="readonly", width=28, font=FONT_UI)
    cb.pack(side="left", padx=(0, PAD_SM))
    row_bt.pack(fill="x", pady=4)

    # Output directory row (custom because it needs a Browse button with label)
    row = tk.Frame(body, bg=BG_CARD)
    make_label(row, "OUTPUT_DIRECTORY", fg=ACCENT_BLUE, bg=BG_CARD,
               font=FONT_MONO_SM, width=22, anchor="w").pack(side="left")
    make_entry(row, app.v_output_dir, width=30).pack(side="left", padx=(0, PAD_SM))
    tk.Button(row, text="Browse…", font=FONT_UI,
              bg=ACCENT_BLUE, fg=BG_DARK,
              activebackground=ACCENT_BLUE, activeforeground=BG_DARK,
              relief="flat", bd=0, padx=10, cursor="hand2",
              command=app._pick_output_dir).pack(side="left")
    row.pack(fill="x", pady=4)

    # Generate button
    app.btn_generate = tk.Button(
        centre, text="  Generate build_config file ",
        font=("Segoe UI", 12, "bold"),
        bg=ACCENT_GREEN, fg=BG_DARK,
        activebackground=ACCENT_GREEN, activeforeground=BG_DARK,
        relief="flat", bd=0, pady=10, cursor="hand2",
        command=app._on_generate,
    )
    app.btn_generate.pack(fill="x", pady=(PAD, 4))

    # Build toggle button
    app.v_build_btn_text = tk.StringVar(value="  Build Project  ")
    app.btn_build = tk.Button(
        centre, textvariable=app.v_build_btn_text,
        font=("Segoe UI", 12, "bold"),
        bg=ACCENT_BLUE, fg=BG_DARK,
        activebackground=ACCENT_BLUE, activeforeground=BG_DARK,
        relief="flat", bd=0, pady=10, cursor="hand2",
        command=app._on_toggle_build,
    )
    app.btn_build.pack(fill="x", pady=(0, 4))

    app.lbl_tip = make_label(centre,
               "Tip: hover over any toggle – green = ON, grey = OFF",
               fg=FG_MUTED, font=("Segoe UI", 8), bg=BG_PANEL)
    app.lbl_tip.pack()

    return tab
