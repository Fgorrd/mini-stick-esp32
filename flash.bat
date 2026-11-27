@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

rem =====================================================================
rem  flash.bat  --  Mini Stick ESP32
rem  Usage:
rem    flash.bat COM3          -> build + flash Bruce from source
rem    flash.bat bin COM3      -> flash ready-made Bruce binary (fastest)
rem    flash.bat smoke COM3    -> flash wiring smoke-test firmware
rem    flash.bat               -> interactive port selection
rem =====================================================================

set "ROOT=%~dp0"
set "MODE=bruce"
set "PORT=%~1"

if /I "%~1"=="smoke" (
    set "MODE=smoke"
    set "PORT=%~2"
)
if /I "%~1"=="bin" (
    set "MODE=bin"
    set "PORT=%~2"
)

if "%PORT%"=="" goto ask_port
goto have_port

:ask_port
echo.
echo Available serial ports:
pio device list
echo.
set /p "PORT=Enter COM port (e.g. COM3): "
if "%PORT%"=="" (
    echo [ERROR] No port specified.
    exit /b 1
)

:have_port
echo.
echo [INFO] Port: %PORT%
echo [INFO] Mode: %MODE%

where pio >nul 2>nul
if errorlevel 1 (
    echo [ERROR] PlatformIO not found. Install:  pip install platformio
    exit /b 1
)

if /I "%MODE%"=="bin" goto flash_bin
if /I "%MODE%"=="smoke" goto flash_smoke

rem ---------------- Bruce ----------------
set "BRUCE=%ROOT%Bruce"
if not exist "%BRUCE%\platformio.ini" set "BRUCE=%ROOT%..\Bruce"
if not exist "%BRUCE%\platformio.ini" (
    echo [ERROR] Bruce repo not found next to this script.
    set /p "BRUCE=Enter full path to Bruce folder: "
)
if not exist "%BRUCE%\platformio.ini" (
    echo [ERROR] platformio.ini not found in: %BRUCE%
    exit /b 1
)

if not exist "%BRUCE%\boards\mini-stick-esp32" mkdir "%BRUCE%\boards\mini-stick-esp32"
xcopy /E /Y /Q "%ROOT%bruce-board\*" "%BRUCE%\boards\mini-stick-esp32\" >nul
echo [INFO] Board files copied to %BRUCE%\boards\mini-stick-esp32

pushd "%BRUCE%"
pio run -e mini-stick-esp32 -t upload --upload-port %PORT%
if errorlevel 1 goto fail
popd
echo.
echo [OK] Bruce flashed to %PORT%
exit /b 0

rem ---------------- Ready-made binary ----------------
:flash_bin
set "BIN=%ROOT%firmware\Bruce-mini-stick-esp32.bin"
if not exist "%BIN%" (
    echo [ERROR] Binary not found: %BIN%
    exit /b 1
)
pushd "%ROOT%"
python -m esptool --chip esp32 --port %PORT% --baud 921600 write_flash 0x0 "%BIN%"
if errorlevel 1 goto fail
popd
echo.
echo [OK] Ready-made Bruce image flashed to %PORT%
exit /b 0

rem ---------------- Smoke test ----------------
:flash_smoke
if not exist "%ROOT%smoke_test\platformio.ini" (
    echo [ERROR] smoke_test folder not found.
    exit /b 1
)
pushd "%ROOT%smoke_test"
pio run -t upload --upload-port %PORT%
if errorlevel 1 goto fail
popd
echo.
echo [OK] Smoke test flashed. Run:  pio device monitor
exit /b 0

:fail
popd
echo.
echo [ERROR] Flash failed. Check COM port, CH340 driver and BOOT button.
exit /b 1
