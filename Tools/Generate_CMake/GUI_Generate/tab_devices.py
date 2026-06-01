"""
tab_devices.py
==============
Devices layer tab for the CMake Config Generator GUI.

Public API
----------
    build_tab(app) -> tk.Frame
"""

import tkinter as tk
from gui_theme import (
    BG_PANEL, BG_CARD,
    ACCENT_GREEN,
    PAD, PAD_SM,
    make_card, make_toggle,
    field_row,
)


def build_tab(app) -> tk.Frame:
    """Return the fully constructed Devices tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    app._section_header(f, "Devices Layer", ACCENT_GREEN).pack(
        fill="x", pady=(PAD, PAD_SM))

    # ── Library Identity card ────────────────────────────────────────────────
    card_out, card = make_card(f, "Library Identity")
    card_out.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body = tk.Frame(card, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body.pack(fill="x")
    field_row(body, "LIB_DEVICES_NAME", app.v_dev_lib_name, bg=BG_CARD).pack(fill="x", pady=3)
    field_row(body, "LIB_DEVICES_DIR",  app.v_dev_lib_dir,  bg=BG_CARD, browse=True).pack(fill="x", pady=3)

    # ── Peripheral Drivers card ──────────────────────────────────────────────
    card_out2, card2 = make_card(f, "Peripheral Drivers")
    card_out2.pack(fill="x", padx=PAD, pady=PAD_SM, ipadx=PAD, ipady=PAD_SM)
    body2 = tk.Frame(card2, bg=BG_CARD, padx=PAD, pady=PAD_SM)
    body2.pack(fill="x")

    devices = [
        ("USE_DHT22",    app.v_use_dht22,    "DHT22 temperature & humidity sensor"),
        ("USE_HMC5883L", app.v_use_hmc5883l, "HMC5883L 3-axis magnetometer"),
        ("USE_MPU6050",  app.v_use_mpu6050,  "MPU6050 IMU (gyro + accelerometer)"),
        ("USE_QMC5883L", app.v_use_qmc5883l, "QMC5883L magnetometer"),
        ("USE_RC522",    app.v_use_rc522,     "RC522 RFID reader (SPI)"),
        ("USE_RF24L01",  app.v_use_rf24l01,   "nRF24L01 2.4 GHz radio transceiver"),
        ("USE_SDCARD_DEV", app.v_use_sdcard_dev, "SD Card physical driver"),
        ("USE_USB_HOST_DEV", app.v_use_usb_host_dev, "USB Host physical driver"),
    ]
    for name, var, desc in devices:
        make_toggle(body2, name, var, desc, bg=BG_CARD).pack(fill="x", pady=2)

    return tab
