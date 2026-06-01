"""
tab_system_startup.py
=====================
System Startup layer tab for the CMake Config Generator GUI.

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
    """Return the fully constructed System Startup tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "System Startup Layer", ACCENT_RED).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_SYSTEM_STARTUP_NAME", app.v_ss_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_SYSTEM_STARTUP_DIR",  app.v_ss_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Features card ────────────────────────────────────────────────────────
    card_out2, card2 = make_card(f, "Features")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")
    make_toggle(body2, "USE_SERIAL_LOG", app.v_use_serial_log,
                "Enable UART/Serial debug logging (-DSERIAL_LOG)",
                bg=BG_CARD).pack(fill="x", pady=3)

    # ── Linker & Memory Configuration card ──────────────────────────────────
    card_out3, card3 = make_card(f, "Linker & Memory Configuration")
    card_out3.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body3 = tk.Frame(card3, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body3.pack(fill="x")
    field_row(body3, "RAM_ORIGIN",      app.v_ram_origin,     bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body3, "RAM_LENGTH",      app.v_ram_length,     bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body3, "MIN_HEAP_SIZE",   app.v_min_heap_size,  bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body3, "MIN_STACK_SIZE",  app.v_min_stack_size, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body3, "FLASH_ORIGIN",    app.v_flash_origin,   bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body3, "FLASH_LENGTH",    app.v_flash_length,   bg=BG_CARD).pack(fill="x", pady=3)

    return tab
