#!/usr/bin/env bash
# =============================================================================
# setup_env.sh
# Auto-setup script cho du an Python_Excel_Project tren Ubuntu/Linux.
#
# Chuc nang:
#   1. Kiem tra Python >= 3.10
#   2. Cai dat python3-venv neu chua co (yeu cau sudo)
#   3. Tao virtual environment (.venv)
#   4. Nang cap pip
#   5. Cai dat cac thu vien trong requirements.txt
#   6. Kich hoat .venv ngay trong terminal hien tai (dung source)
#
# Cach chay:
#   chmod +x setup_env.sh
#   source ./setup_env.sh     <- dung 'source' (hoac '. ./setup_env.sh')
#                                de kich hoat .venv ngay trong session nay
#   # hoac chi setup ma khong kich hoat venv:
#   bash ./setup_env.sh
# =============================================================================

set -euo pipefail

# ─── Mau in console ───────────────────────────────────────────────────────────
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m'   # No Color / Reset

step() { echo -e "\n${CYAN}[>>] $1${NC}"; }
ok()   { echo -e "  ${GREEN}[OK]${NC} $1"; }
warn() { echo -e "  ${YELLOW}[!!]${NC} $1"; }
fail() { echo -e "  ${RED}[XX]${NC} $1"; exit 1; }

# ─── Duong dan goc: thu muc chua script nay ───────────────────────────────────
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$SCRIPT_DIR"
cd "$PROJECT_ROOT"

echo ""
echo -e "${MAGENTA}======================================================"
echo    "   SETUP MOI TRUONG - Python Excel Project"
echo -e "======================================================${NC}"

# ─── 1. Tim Python >= 3.10 ────────────────────────────────────────────────────
step "Kiem tra Python..."

PYTHON_CMD=""
for cmd in python3.12 python3.11 python3.10 python3 python; do
    if command -v "$cmd" &>/dev/null; then
        version_str=$("$cmd" --version 2>&1)
        if [[ "$version_str" =~ Python\ ([0-9]+)\.([0-9]+) ]]; then
            major="${BASH_REMATCH[1]}"
            minor="${BASH_REMATCH[2]}"
            if (( major >= 3 && minor >= 10 )); then
                PYTHON_CMD="$cmd"
                ok "Tim thay: $version_str  (lenh: '$cmd')"
                break
            else
                warn "Phat hien $version_str nhung can Python >= 3.10"
            fi
        fi
    fi
done

if [[ -z "$PYTHON_CMD" ]]; then
    fail "Khong tim thay Python >= 3.10. Cai dat bang:\n  sudo apt update && sudo apt install -y python3.12 python3.12-venv"
fi

# ─── 2. Kiem tra module venv co san khong ─────────────────────────────────────
step "Kiem tra module venv..."

if ! "$PYTHON_CMD" -m venv --help &>/dev/null; then
    warn "Module 'venv' chua duoc cai. Dang thu cai qua apt..."
    PYTHON_VER=$("$PYTHON_CMD" -c "import sys; print(f'{sys.version_info.major}.{sys.version_info.minor}')")
    if command -v apt &>/dev/null; then
        sudo apt update -qq && sudo apt install -y "python${PYTHON_VER}-venv"
    elif command -v apt-get &>/dev/null; then
        sudo apt-get update -qq && sudo apt-get install -y "python${PYTHON_VER}-venv"
    else
        fail "Khong the tu dong cai python-venv. Vui long cai thu cong."
    fi
    ok "Da cai python${PYTHON_VER}-venv."
else
    ok "Module venv co san."
fi

# ─── 3. Kiem tra / Tao virtual environment ────────────────────────────────────
step "Kiem tra virtual environment (.venv)..."

VENV_PATH="$PROJECT_ROOT/.venv"
VENV_PYTHON="$VENV_PATH/bin/python"
VENV_PIP="$VENV_PATH/bin/pip"
VENV_ACTIVATE="$VENV_PATH/bin/activate"

if [[ -x "$VENV_PYTHON" ]]; then
    ok "Da ton tai .venv tai: $VENV_PATH"
else
    warn ".venv chua co, dang tao..."
    "$PYTHON_CMD" -m venv "$VENV_PATH"
    ok "Da tao .venv thanh cong."
fi

# ─── 4. Nang cap pip ──────────────────────────────────────────────────────────
step "Nang cap pip..."
"$VENV_PYTHON" -m pip install --upgrade pip --quiet
ok "pip da duoc cap nhat."

# ─── 5. Cai dat cac thu vien tu requirements.txt ─────────────────────────────
step "Cai dat thu vien tu requirements.txt..."

REQ_FILE="$PROJECT_ROOT/requirements.txt"
if [[ ! -f "$REQ_FILE" ]]; then
    fail "Khong tim thay requirements.txt tai: $REQ_FILE"
fi

"$VENV_PIP" install -r "$REQ_FILE"
ok "Tat ca thu vien da duoc cai dat."

# ─── 5.5. Kiem tra va cai dat pyserial ───────────────────────────────────────
step "Kiem tra thu vien pyserial..."
if ! "$VENV_PIP" show pyserial > /dev/null 2>&1; then
    warn "Chua co pyserial, dang cai dat..."
    "$VENV_PIP" install pyserial
    if [ $? -ne 0 ]; then
        fail "Cai dat pyserial that bai."
    fi
    ok "Da cai dat pyserial."
else
    ok "Da co san pyserial."
fi

# ─── 6. Xac nhan cac package da cai ──────────────────────────────────────────
step "Xac nhan cac package da cai..."
"$VENV_PIP" show openpyxl | grep -E "^(Name|Version|Location)" | while IFS= read -r line; do
    ok "$line"
done

# ─── 7. Kich hoat venv trong session hien tai ────────────────────────────────
step "Kich hoat virtual environment cho session nay..."

# Kich hoat chi co hieu luc khi script duoc chay bang 'source'
if [[ "${BASH_SOURCE[0]}" != "${0}" ]]; then
    # Script dang duoc 'source'd -> co the kich hoat truc tiep
    # shellcheck disable=SC1090
    source "$VENV_ACTIVATE"
    ok "Da kich hoat .venv. PREFIX shell se doi thanh '(.venv)'."
else
    # Script dang chay nhu subprocess -> khong the luu trang thai venv len shell cha
    warn "Script dang chay bang 'bash', khong phai 'source'."
    warn "Venv chua duoc kich hoat trong terminal nay."
    warn "Chay lai bang lenh sau de kich hoat:"
    warn "  source ./setup_env.sh"
    warn "Hoac kich hoat thu cong:"
    warn "  source .venv/bin/activate"
fi

# ─── Hoan tat ─────────────────────────────────────────────────────────────────
echo ""
echo -e "${MAGENTA}======================================================"
echo -e "${GREEN}   SETUP HOAN TAT!${NC}"
echo -e "${MAGENTA}======================================================${NC}"
echo ""
echo -e "  De chay chuong trinh:"
echo -e "  ${YELLOW}  .venv/bin/python -X utf8 generate_cmake.py${NC}"
echo ""
echo -e "  De kich hoat lai .venv trong lan sau:"
echo -e "  ${YELLOW}  source .venv/bin/activate${NC}"
echo ""
