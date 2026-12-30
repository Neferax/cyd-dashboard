@echo off
setlocal EnableExtensions
cd /d "%~dp0"

title CYD Dashboard - Flash Tool

if "%~1"=="" (
    set /p "PORT=ESP32 COM port (for example COM6): "
) else (
    set "PORT=%~1"
)

if not defined PORT (
    echo ERROR: No COM port specified.
    pause
    exit /b 1
)

if not exist "bootloader.bin" (
    echo ERROR: bootloader.bin is missing.
    echo Extract ALL files from the ZIP into the same folder.
    pause
    exit /b 1
)
if not exist "partitions.bin" (
    echo ERROR: partitions.bin is missing.
    echo Extract ALL files from the ZIP into the same folder.
    pause
    exit /b 1
)
if not exist "firmware.bin" (
    echo ERROR: firmware.bin is missing.
    echo Extract ALL files from the ZIP into the same folder.
    pause
    exit /b 1
)

set "PYTHON="
where py >nul 2>&1
if not errorlevel 1 set "PYTHON=py -3"
if not defined PYTHON (
    where python >nul 2>&1
    if not errorlevel 1 set "PYTHON=python"
)

if not defined PYTHON (
    echo ERROR: Python 3 was not found.
    echo Install Python 3 from https://www.python.org/downloads/windows/
    echo During setup, enable "Add python.exe to PATH".
    pause
    exit /b 1
)

call %PYTHON% -m esptool version >nul 2>&1
if errorlevel 1 (
    echo Installing esptool...
    call %PYTHON% -m pip install --upgrade esptool
    if errorlevel 1 (
        echo ERROR: Could not install esptool.
        pause
        exit /b 1
    )
)

echo.
echo Flashing CYD Dashboard to %PORT% ...
echo Keep the display connected by USB.
echo.
call %PYTHON% -m esptool --chip esp32 --port "%PORT%" --baud 460800 write-flash -z 0x1000 "bootloader.bin" 0x8000 "partitions.bin" 0x10000 "firmware.bin"
if errorlevel 1 (
    echo.
    echo FLASH FAILED.
    echo Check Device Manager for the correct COM port.
    echo Close Serial Monitor or any program using that COM port.
    echo If connection fails, hold the display's BOOT button while starting the flash.
    pause
    exit /b 1
)

echo.
echo FLASH COMPLETE. You can disconnect USB and restart the display.
pause
