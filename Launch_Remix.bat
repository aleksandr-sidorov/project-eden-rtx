@echo off
setlocal
cd /d "%~dp0"

if not exist "runtime\Eden.exe" (
    echo [ERROR] runtime\Eden.exe not found. Run: python tools\setup_runtime.py
    pause
    exit /b 1
)
if not exist "runtime\d3d8.dll" (
    echo [INFO] Building runtime\d3d8.dll...
    call "src\d3d8_shim\build.bat" || pause && exit /b 1
)

start "" /b pythonw "%~dp0tools\launch_remix.py" 1920 1080 -nomovies
