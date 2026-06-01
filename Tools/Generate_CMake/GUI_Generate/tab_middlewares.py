"""
tab_middlewares.py
==================
Middlewares layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD,
    ACCENT_MAUVE,
    PAD, PAD_SM,
    make_card, make_toggle,
    field_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Middlewares tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Middlewares Layer", ACCENT_MAUVE).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_MIDDLEWARES_NAME", app.v_mw_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_MIDDLEWARES_DIR",  app.v_mw_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Middleware Components card ───────────────────────────────────────────
    card_out2, card2 = make_card(f, "Middleware Components")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    middlewares = [
        ("USE_MCUBOOT",   app.v_use_mcuboot,   "MCUBoot secure bootloader"),
        ("USE_TINYCRYPT", app.v_use_tinycrypt,  "TinyCrypt lightweight crypto library"),
        ("USE_FATFS",     app.v_use_fatfs,      "FatFs FAT filesystem layer"),
        ("USE_MICRORL",   app.v_use_microrl,    "MicroRL command-line shell"),
    ]
    for name, var, desc in middlewares:
        make_toggle(body2, name, var, desc, bg=BG_CARD).pack(fill="x", pady=2)

    return tab
