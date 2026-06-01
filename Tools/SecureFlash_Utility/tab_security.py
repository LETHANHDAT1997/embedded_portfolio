"""
tab_security.py
===============
Security Tab for SecureFlash Utility — generates keys and signs firmware dynamically based on selected algorithm.
"""

import tkinter as tk
from tkinter import messagebox
import os
import subprocess
import threading
from gui_theme import (
    BG_PANEL, BG_CARD, BG_DARK, BG_INPUT,
    FG_PRIMARY, FG_MUTED, FG_SECONDARY,
    ACCENT_BLUE, ACCENT_GREEN, ACCENT_MAUVE, ACCENT_RED,
    FONT_UI, FONT_UI_BOLD, FONT_MONO_SM, FONT_MONO,
    PAD, PAD_SM,
    make_label, make_card, field_row, dropdown_row,
)

def build_tab(app) -> tk.Frame:
    """Return the constructed Security tab frame."""
    tab = tk.Frame(app.nb, bg=BG_PANEL)
    f = app._scrollable(tab)

    # Title Banner
    app._section_header(f, "🔑 Secure Key & Signing Utility", ACCENT_MAUVE).pack(fill="x", pady=(10, PAD))

    # Grid container for side-by-side or stacked cards
    grid = tk.Frame(f, bg=BG_PANEL)
    grid.pack(fill="both", expand=True, padx=PAD)

    script_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    app.v_crypto_algo = tk.StringVar(value="SHA256_ECDSA_P256_AES_128_CCM_Encryption")

    # Set default keygen directory dynamically
    default_keygen_dir = os.path.abspath(os.path.join(script_dir, "FirmwareSecure", "SHA256_ECDSA_P256_AES_128_CCM_Encryption", "keys"))
    app.v_keygen_dir = tk.StringVar(value=default_keygen_dir)

    # String vars for general parameters
    default_firmware_path = os.path.abspath(os.path.join(script_dir, "..", "build", "MyCProject.bin"))
    app.v_sig_fw = tk.StringVar(value=default_firmware_path)
    
    default_key_path = os.path.join(default_keygen_dir, "private_key.pem")
    app.v_sig_key = tk.StringVar(value=default_key_path)
    
    app.v_sig_version = tk.StringVar(value="0x00000001")
    
    default_signed_output = os.path.abspath(os.path.join(script_dir, "..", "build", "Firmware.signed"))
    app.v_sig_output = tk.StringVar(value=default_signed_output)

    # ────────────────────────────────────────────────────────────────────────
    # 1. GENERAL PARAMETERS CARD (Inputs grouped at the top)
    # ────────────────────────────────────────────────────────────────────────
    card_gen_outer, card_gen = make_card(grid, "General parameters")
    card_gen_outer.pack(fill="x", ipady=PAD_SM, pady=(0, PAD))

    gen_body = tk.Frame(card_gen, bg=BG_CARD, padx=PAD, pady=PAD)
    gen_body.pack(fill="x")

    dropdown_row(gen_body, "CRYPTO_ALGORITHM", app.v_crypto_algo,
                 ["SHA256_ECDSA_P256_AES_128_CCM_Encryption", "SHA256_RSA2048_Encryption"], bg=BG_CARD).pack(fill="x", pady=4)

    field_row(gen_body, "RAW_FIRMWARE_BIN", app.v_sig_fw, browse=True, is_file=True,
              file_types=[("Binary Files", "*.bin"), ("All Files", "*.*")], bg=BG_CARD).pack(fill="x", pady=4)

    field_row(gen_body, "PRIVATE_KEY_PEM", app.v_sig_key, browse=True, is_file=True,
              file_types=[("PEM Files", "*.pem"), ("All Files", "*.*")], bg=BG_CARD).pack(fill="x", pady=4)

    field_row(gen_body, "FIRMWARE_VERSION", app.v_sig_version, browse=False, bg=BG_CARD).pack(fill="x", pady=4)

    field_row(gen_body, "SIGNED_OUTPUT_FILE", app.v_sig_output, browse=True, is_file=True,
              file_types=[("Signed Files", "*.signed"), ("Binary Files", "*.bin"), ("All Files", "*.*")], bg=BG_CARD).pack(fill="x", pady=4)

    # ────────────────────────────────────────────────────────────────────────
    # 2. KEY GENERATION CARD
    # ────────────────────────────────────────────────────────────────────────
    card_kg_outer, card_kg = make_card(grid, "Secure Cryptographic Key Generator")
    card_kg_outer.pack(fill="x", ipady=PAD_SM, pady=(0, PAD))

    kg_body = tk.Frame(card_kg, bg=BG_CARD, padx=PAD, pady=PAD)
    kg_body.pack(fill="x")

    field_row(kg_body, "KEY_OUTPUT_DIR", app.v_keygen_dir, browse=True, is_file=False, bg=BG_CARD).pack(
        fill="x", pady=4
    )

    # C-Array Text Box with scrollbar for pasting generated keys (ECDSA Public & AES CCM)
    lbl_c_array = make_label(kg_body, "Generated C-Arrays (Paste both keys into your bootloader's configuration):", 
                             font=FONT_UI_BOLD, fg=FG_SECONDARY, bg=BG_CARD)
    lbl_c_array.pack(anchor="w", pady=(10, 2))
    
    array_frame = tk.Frame(kg_body, bg=BG_INPUT, bd=0)
    array_frame.pack(fill="x", pady=2)
    
    app.txt_public_key = tk.Text(
        array_frame, height=5, font=FONT_MONO_SM, bg=BG_INPUT, fg=FG_PRIMARY,
        insertbackground=FG_PRIMARY, relief="flat", bd=0, wrap="none"
    )
    app.txt_public_key.pack(side="left", fill="x", expand=True, padx=4, pady=4)
    
    sb_txt = tk.Scrollbar(array_frame, orient="vertical", command=app.txt_public_key.yview)
    app.txt_public_key.configure(yscrollcommand=sb_txt.set)
    sb_txt.pack(side="right", fill="y")
    
    app.txt_public_key.insert("1.0", "// Generated C-arrays (ECDSA public key and AES CCM key) will appear here after generation...")
    app.txt_public_key.config(state="disabled")

    # Instruction note for using the generated keys
    lbl_hint = make_label(kg_body, "ℹ️ Hướng dẫn: copy 2 mảng C-array ở trên và paste vào SHA256_ECDSA_P256_AES_128_CCM_Encryption.h để cấu hình Bootloader.",
                          font=FONT_MONO_SM, fg=ACCENT_BLUE, bg=BG_CARD)
    lbl_hint.pack(anchor="w", pady=(4, 0))

    # ────────────────────────────────────────────────────────────────────────
    # 3. SIGN ACTION BUTTON (Placed at the very bottom)
    # ────────────────────────────────────────────────────────────────────────
    btn_sign = tk.Button(
        grid, text="  Generate Keys & Sign Firmware  ",
        font=FONT_UI_BOLD, bg=ACCENT_GREEN, fg=BG_DARK,
        activebackground=ACCENT_GREEN, activeforeground=BG_DARK,
        relief="flat", bd=0, pady=10, cursor="hand2",
        command=lambda: sign_firmware_action(app)
    )
    btn_sign.pack(fill="x", pady=(10, PAD))

    # ── Dropdown trace handler to make everything dynamic ────────────────────
    def _on_algo_change(*args):
        algo = app.v_crypto_algo.get()
        new_keygen_dir = os.path.abspath(os.path.join(script_dir, "FirmwareSecure", algo, "keys"))
        app.v_keygen_dir.set(new_keygen_dir)
        
        new_key_path = os.path.join(new_keygen_dir, "private_key.pem")
        app.v_sig_key.set(new_key_path)
        
        new_output = os.path.abspath(os.path.join(script_dir, "..", "build", "Firmware.signed"))
        app.v_sig_output.set(new_output)
        
        # Update texts dynamically
        lbl_c_array.config(text=f"Generated C-Arrays (Paste both keys into your bootloader configuration):")
        btn_sign.config(text=f"  Generate Keys & Sign Firmware ")

    app.v_crypto_algo.trace_add("write", _on_algo_change)
    
    # Fire initial update to set names based on default value
    _on_algo_change()

    return tab


def format_c_array(name, data):
    lines = [f"  // Paste đoạn này vào SHA256_ECDSA_P256_AES_128_CCM_Encryption.h:"]
    lines.append(f"  static const uint8_t {name}[{len(data)}U] = {{")
    hex_vals = [f"0x{b:02x}U" for b in data]
    for i in range(0, len(hex_vals), 16):
        chunk = ", ".join(hex_vals[i:i+16])
        lines.append(f"      {chunk},")
    lines.append("  };")
    return "\n".join(lines)


def display_c_array(app, text):
    app.txt_public_key.config(state="normal")
    app.txt_public_key.delete("1.0", "end")
    app.txt_public_key.insert("1.0", text)
    app.txt_public_key.config(state="disabled")


def sign_firmware_action(app):
    """Run dynamic algo script to sign firmware binary, automatically generating keys if they do not exist."""
    fw = app.v_sig_fw.get().strip()
    key = app.v_sig_key.get().strip()
    version = app.v_sig_version.get().strip()
    out = app.v_sig_output.get().strip()
    key_dir = app.v_keygen_dir.get().strip()
    
    if not fw or not os.path.exists(fw):
        messagebox.showerror("Error", f"Raw firmware binary does not exist:\n{fw}")
        return
    if not key:
        messagebox.showerror("Error", "Please provide a private key path.")
        return
    if not version:
        messagebox.showerror("Error", "Please provide a firmware version (hex).")
        return
    if not out:
        messagebox.showerror("Error", "Please provide an output path.")
        return
    if not key_dir:
        messagebox.showerror("Error", "Please select a key directory.")
        return

    # Check if we need to generate keys first
    key_exists = os.path.exists(key)
    aes_key_path = os.path.join(key_dir, "aes_key.bin")
    aes_exists = os.path.exists(aes_key_path)
    need_keygen = (not key_exists) or (not aes_exists)

    algo = app.v_crypto_algo.get()
    if algo == "SHA256_RSA2048_Encryption":
        messagebox.showerror("Unsupported Algorithm", "RSA-2048 signing is not currently implemented in the security service. Please select the active 'SHA256_ECDSA_P256_AES_128_CCM_Encryption' algorithm.")
        return

    script_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    sign_script = os.path.join(script_dir, "FirmwareSecure", algo, f"{algo.lower()}.py")
    
    if not os.path.exists(sign_script):
        messagebox.showerror("Error", f"Could not find signing script:\n{sign_script}")
        return

    app.status_var.set(f"Processing firmware via {algo}...")
    app.log(f"[INFO] Signing {fw} via {algo} (Need Keygen: {need_keygen})...")
    
    def run():
        try:
            # If keys don't exist, we run with --genkey to generate them on-the-fly!
            if need_keygen:
                os.makedirs(key_dir, exist_ok=True)
                cmd = ["python3", sign_script, "--firmware", fw, "--key", key, "--aes-key", aes_key_path, "--version", version, "--output", out, "--genkey", "--keydir", key_dir]
            else:
                cmd = ["python3", sign_script, "--firmware", fw, "--key", key, "--aes-key", aes_key_path, "--version", version, "--output", out]
                
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            stdout, stderr = proc.communicate()
            
            if proc.returncode == 0:
                app.status_var.set("✔ Keys & firmware processed successfully.")
                app.log(stdout)
                
                # Extract C-arrays to display
                c_array_text = ""
                if need_keygen:
                    # Capture generated arrays directly from stdout
                    lines = stdout.splitlines()
                    c_array_lines = []
                    capture = False
                    for line in lines:
                        if "// Paste đoạn này" in line:
                            capture = True
                        if capture:
                            c_array_lines.append(line)
                        if capture and "};" in line:
                            capture = False
                            c_array_lines.append("")
                    c_array_text = "\n".join(c_array_lines).strip()
                else:
                    # Keys already existed, load them manually from raw files to keep UI updated!
                    pub_bin_path = os.path.join(key_dir, "public_key_raw.bin")
                    aes_bin_path = os.path.join(key_dir, "aes_key.bin")
                    if os.path.exists(pub_bin_path) and os.path.exists(aes_bin_path):
                        with open(pub_bin_path, "rb") as f:
                            pub_data = f.read()
                        with open(aes_bin_path, "rb") as f:
                            aes_data = f.read()
                        c_array_text = format_c_array("ECDSA_PUBLIC_KEY", pub_data) + "\n\n" + format_c_array("AES_CCM_KEY", aes_data)

                if c_array_text:
                    app.after(0, lambda: display_c_array(app, c_array_text))
                
                messagebox.showinfo("Success", f"Firmware successfully signed:\n{out}")
            else:
                app.status_var.set("✘ Processing failed.")
                app.log(f"[ERROR] {stderr}\n{stdout}")
                messagebox.showerror("Error", f"Processing failed:\n{stderr}")
        except Exception as e:
            app.status_var.set(f"✘ Error: {e}")
            app.log(f"[EXCEPTION] {e}")
            messagebox.showerror("Exception", str(e))
            
    threading.Thread(target=run, daemon=True).start()
