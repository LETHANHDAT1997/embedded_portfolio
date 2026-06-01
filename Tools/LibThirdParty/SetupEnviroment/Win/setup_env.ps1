<#
.SYNOPSIS
    Auto-setup script cho du an Python_Excel_Project.
    - Kiem tra Python >= 3.10
    - Tao virtual environment (.venv)
    - Cai dat cac thu vien trong requirements.txt
    - (Tuy chon) Kich hoat .venv ngay trong session hien tai
#>

# ─── Mau in console ───────────────────────────────────────────────────────────
function Write-Step   { param($msg) Write-Host "`n[>>] $msg" -ForegroundColor Cyan }
function Write-Ok     { param($msg) Write-Host "  [OK] $msg"  -ForegroundColor Green }
function Write-Warn   { param($msg) Write-Host "  [!!] $msg"  -ForegroundColor Yellow }
function Write-Fail   { param($msg) Write-Host "  [XX] $msg"  -ForegroundColor Red; exit 1 }

# ─── Duong dan goc cua du an (thu muc chua script nay) ────────────────────────
$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Definition
Set-Location $ProjectRoot

Write-Host ""
Write-Host "======================================================" -ForegroundColor Magenta
Write-Host "   SETUP MOI TRUONG - Python Excel Project" -ForegroundColor Magenta
Write-Host "======================================================" -ForegroundColor Magenta

# ─── 1. Kiem tra Python ───────────────────────────────────────────────────────
Write-Step "Kiem tra Python..."

$pythonCmd = $null
foreach ($cmd in @("python", "python3", "py")) {
    try {
        $ver = & $cmd --version 2>&1
        if ($ver -match "Python (\d+)\.(\d+)") {
            $major = [int]$Matches[1]
            $minor = [int]$Matches[2]
            if ($major -ge 3 -and $minor -ge 10) {
                $pythonCmd = $cmd
                Write-Ok "Tim thay: $ver  (lenh: '$cmd')"
                break
            } else {
                Write-Warn "Phat hien $ver nhung can Python >= 3.10"
            }
        }
    } catch { <# lenh khong ton tai, thu cai tiep #> }
}

if (-not $pythonCmd) {
    Write-Fail "Khong tim thay Python >= 3.10. Tai tai: https://www.python.org/downloads/"
}

# ─── 2. Kiem tra / Tao virtual environment ────────────────────────────────────
Write-Step "Kiem tra virtual environment (.venv)..."

$VenvPath    = Join-Path $ProjectRoot ".venv"
$VenvPython  = Join-Path $VenvPath "Scripts\python.exe"
$VenvPip     = Join-Path $VenvPath "Scripts\pip.exe"
$VenvActivate= Join-Path $VenvPath "Scripts\Activate.ps1"

if (Test-Path $VenvPython) {
    Write-Ok "Da ton tai .venv tai: $VenvPath"
} else {
    Write-Warn ".venv chua co, dang tao..."
    & $pythonCmd -m venv "$VenvPath"
    if ($LASTEXITCODE -ne 0) { Write-Fail "Khong the tao virtual environment." }
    Write-Ok "Da tao .venv thanh cong."
}

# ─── 3. Nang cap pip ben trong venv ───────────────────────────────────────────
Write-Step "Nang cap pip..."
& $VenvPython -m pip install --upgrade pip --quiet
Write-Ok "pip da duoc cap nhat."

# ─── 4. Cai dat cac thu vien tu requirements.txt ──────────────────────────────
Write-Step "Cai dat thu vien tu requirements.txt..."

$ReqFile = Join-Path $ProjectRoot "requirements.txt"
if (-not (Test-Path $ReqFile)) {
    Write-Fail "Khong tim thay requirements.txt tai: $ReqFile"
}

& $VenvPip install -r "$ReqFile"
if ($LASTEXITCODE -ne 0) { Write-Fail "Cai dat thu vien that bai." }
Write-Ok "Tat ca thu vien da duoc cai dat."

# ─── 4.5. Kiem tra va cai dat pyserial ────────────────────────────────────────
Write-Step "Kiem tra thu vien pyserial..."
$pyserialStatus = & $VenvPip show pyserial 2>$null
if (-not $pyserialStatus) {
    Write-Warn "Chua co pyserial, dang cai dat..."
    & $VenvPip install pyserial
    if ($LASTEXITCODE -ne 0) { Write-Fail "Cai dat pyserial that bai." }
    Write-Ok "Da cai dat pyserial."
} else {
    Write-Ok "Da co san pyserial."
}

# ─── 5. Xac nhan thu vien da cai ──────────────────────────────────────────────
Write-Step "Xac nhan cac package da cai..."
& $VenvPip show openpyxl | Select-String "^Name|^Version|^Location" | ForEach-Object {
    Write-Ok "  $_"
}

# ─── 6. Kich hoat venv trong session hien tai (neu co the) ────────────────────
Write-Step "Kich hoat virtual environment cho session nay..."
try {
    & $VenvActivate
    Write-Ok "Da kich hoat .venv. Prompt se doi thanh '(.venv)'."
} catch {
    Write-Warn "Khong the tu dong kich hoat. Chay thu cong:"
    Write-Warn "  .\.venv\Scripts\Activate.ps1"
}

# ─── Hoan tat ─────────────────────────────────────────────────────────────────
Write-Host ""
Write-Host "======================================================" -ForegroundColor Magenta
Write-Host "   SETUP HOAN TAT!" -ForegroundColor Green
Write-Host "======================================================" -ForegroundColor Magenta
Write-Host ""
Write-Host "  De chay chuong trinh:" -ForegroundColor White
Write-Host "    .\.venv\Scripts\python.exe -X utf8 generate_cmake.py" -ForegroundColor Yellow
Write-Host ""
Write-Host "  De kich hoat lai .venv trong lan sau:" -ForegroundColor White
Write-Host "    .\.venv\Scripts\Activate.ps1" -ForegroundColor Yellow
Write-Host ""
