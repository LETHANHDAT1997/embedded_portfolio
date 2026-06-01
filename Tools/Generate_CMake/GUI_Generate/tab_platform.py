"""
tab_platform.py
===============
Platform layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD,
    ACCENT_YELLOW,
    PAD, PAD_SM,
    make_card, make_toggle, make_separator,
    field_row, dropdown_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Platform tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Platform Layer", ACCENT_YELLOW).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_PLATFORM_NAME", app.v_plat_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_PLATFORM_DIR",  app.v_plat_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── RTOS & Driver Options card ───────────────────────────────────────────
    card_out2, card2 = make_card(f, "RTOS & Driver Options")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    make_toggle(body2, "USE_FREERTOS", app.v_use_freertos,
                "Enable FreeRTOS support", bg=BG_CARD).pack(fill="x", pady=3)
    make_separator(body2, BG_CARD).pack(fill="x", pady=6)
    dropdown_row(body2, "PLATFORM_DRIVER", app.v_platform_drv,
                 ["USE_HAL_DRIVER", "USE_LL_DRIVER"], bg=BG_CARD).pack(fill="x", pady=3)
    dropdown_row(body2, "MCU_FAMILY", app.v_mcu_family,
                 ["STM32F446xx", "STM32L476xx", "STM32H743xx",
                  "STM32F103xx", "STM32G474xx"], bg=BG_CARD).pack(fill="x", pady=3)

    return tab
