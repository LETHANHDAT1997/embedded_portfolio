"""
tab_libraries.py
================
Libraries layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD,
    ACCENT_RED,
    PAD, PAD_SM,
    make_card, make_toggle,
    field_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Libraries tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Libraries Layer", ACCENT_RED).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_LIBRARIES_NAME", app.v_lib_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_LIBRARIES_DIR",  app.v_lib_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Lib_Math sub-group ───────────────────────────────────────────────────
    card_out2, card2 = make_card(f, "Lib_Math  —  Algorithm modules")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    math_libs = [
        ("USE_KALMAN_FILTER",   app.v_use_kalman,    "1D/2D Kalman filter"),
        ("USE_MADGWICK_FILTER", app.v_use_madgwick,  "Madgwick AHRS filter"),
        ("USE_PID",             app.v_use_pid,        "PID controller"),
        ("USE_MATH_ULTILITY",   app.v_use_math_util, "Math utility helpers"),
    ]
    for name, var, desc in math_libs:
        make_toggle(body2, name, var, desc, bg=BG_CARD).pack(fill="x", pady=2)

    # ── Lib_Utility sub-group ────────────────────────────────────────────────
    card_out3, card3 = make_card(f, "Lib_Utility  —  Data structure modules")
    card_out3.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body3 = tk.Frame(card3, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body3.pack(fill="x")

    util_libs = [
        ("USE_RING_BUFFER",  app.v_use_ring_buf, "Circular / ring buffer"),
        ("USE_ELAPSED_TIME", app.v_use_elapsed,  "Elapsed-time tracker"),
    ]
    for name, var, desc in util_libs:
        make_toggle(body3, name, var, desc, bg=BG_CARD).pack(fill="x", pady=2)

    return tab
