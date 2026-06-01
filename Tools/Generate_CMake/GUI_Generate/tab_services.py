"""
tab_services.py
===============
Services layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD,
    ACCENT_YELLOW,
    PAD, PAD_SM,
    make_card, make_toggle,
    field_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Services tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Services Layer", ACCENT_YELLOW).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_SERVICES_NAME", app.v_svc_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_SERVICES_DIR",  app.v_svc_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Service Modules card ─────────────────────────────────────────────────
    card_out2, card2 = make_card(f, "Service Modules")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    services = [
        ("USE_ORIENTATION_SENSOR", app.v_use_orient,
         "AHRS / IMU orientation service (Madgwick + MPU6050/QMC5883L)"),
        ("USE_RADIO",              app.v_use_radio,   "RF24L01 radio service"),
        ("USE_RFID",               app.v_use_rfid,    "RFID RC522 service"),
        ("USE_SD_CARD",            app.v_use_sdcard,  "SD card storage service (via FatFs)"),
        ("USE_USB_DRIVE",          app.v_use_usb,     "USB mass-storage driver service"),
        ("USE_SHA256_ECDSA_P256_AES_128_CCM",  app.v_use_sha256_ecdsa_p256_aes_128_ccm, "Secure Firmware Hash & Signature Verification service (TinyCrypt)"),
    ]
    for name, var, desc in services:
        make_toggle(body2, name, var, desc, bg=BG_CARD).pack(fill="x", pady=2)

    return tab
