"""
tab_application.py
==================
Application layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD, BG_INPUT,
    FG_MUTED,
    ACCENT_BLUE,
    PAD, PAD_SM,
    make_label, make_card, make_toggle, make_separator,
    field_row, dropdown_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Application tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Application Layer", ACCENT_BLUE).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_APPLICATION_NAME", app.v_app_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_APPLICATION_DIR",  app.v_app_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Application Mode card ────────────────────────────────────────────────
    card_out2, card2 = make_card(f, "Application Mode")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    make_label(body2,
               "Select target application type:",
               fg=FG_MUTED, font=("Segoe UI", 8), bg=BG_CARD).pack(anchor="w", pady=(0, PAD_SM))

    app_options = ["FreeRTOS_Test", "BareMetal_Test", "BootLoader_Test"]
    dropdown_row(body2, "USE_APPLICATION", app.v_app_name,
                 app_options, bg=BG_CARD).pack(fill="x", pady=3)

    return tab
