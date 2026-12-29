@echo off
setlocal

if "%~1"=="" (
    set /p PORT=ESP32 COM port (for example COM6): 
) else (
    set "PORT=%~1"
)

if "%PORT%"=="" (
    echo No COM port specified.
    pause
    exit /b 1
)

py -m esptool version >nul 2>&1
if errorlevel 1 (
    echo Installing esptool...
    py -m pip install esptool
    if errorlevel 1 (
        echo Could not install esptool.
        pause
        exit /b 1
    )
)

echo.
echo Flashing CYD Dashboard to %PORT% ...
py -m esptool --chip esp32 --port "%PORT%" --baud 460800 write-flash -z 0x1000 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin
if errorlevel 1 (
    echo.
    echo Flash failed. Check the COM port and USB connection.
    pause
    exit /b 1
)

echo.
echo Flash complete. Restarting the display.
pause
