@echo off
chcp 65001 >nul
title WorldCupLive-ESP 一键烧录
echo ========================================
echo   WorldCupLive-ESP 固件烧录工具
echo ========================================
echo.

:: 配置路径
set "ESPTOOL=C:\Users\darkn\Downloads\M5Burner-v3-beta-win-x64\packages\tool\esptool.exe"
set "PORT=COM10"
set "BAUD=921600"
set "FIRMWARE_DIR=firmware"

:: 检查文件
if not exist "%ESPTOOL%" (
    echo [错误] 找不到 esptool.exe
    echo 请检查路径: %ESPTOOL%
    pause
    exit /b 1
)

if not exist "%FIRMWARE_DIR%\bootloader.bin" (
    echo [错误] 找不到 bootloader.bin
    echo 请先编译固件，将 bootloader.bin 放入 %FIRMWARE_DIR% 目录
    pause
    exit /b 1
)

if not exist "%FIRMWARE_DIR%\partitions.bin" (
    echo [错误] 找不到 partitions.bin
    pause
    exit /b 1
)

if not exist "%FIRMWARE_DIR%\app.bin" (
    echo [错误] 找不到 app.bin (主固件)
    pause
    exit /b 1
)

if not exist "%FIRMWARE_DIR%\littlefs.bin" (
    echo [警告] 找不到 littlefs.bin (文件系统)
    echo 国旗、音频等资源将不会上传！
    echo 建议先运行: pio run -t buildfs
    pause
)

echo [1/3] 擦除 Flash...
"%ESPTOOL%" --port %PORT% --baud %BAUD% erase_flash
if errorlevel 1 (
    echo [错误] 擦除失败，请检查端口和连接
    pause
    exit /b 1
)

echo.
echo [2/3] 烧录固件 (bootloader + partitions + app)...
"%ESPTOOL%" --port %PORT% --baud %BAUD% --before default_reset --after hard_reset write_flash -z ^
  0x0 %FIRMWARE_DIR%\bootloader.bin ^
  0x8000 %FIRMWARE_DIR%\partitions.bin ^
  0x10000 %FIRMWARE_DIR%\app.bin
if errorlevel 1 (
    echo [错误] 固件烧录失败
    pause
    exit /b 1
)

echo.
if exist "%FIRMWARE_DIR%\littlefs.bin" (
    echo [3/3] 烧录文件系统 (LittleFS)...
    "%ESPTOOL%" --port %PORT% --baud %BAUD% write_flash -z 0x410000 %FIRMWARE_DIR%\littlefs.bin
    if errorlevel 1 (
        echo [警告] 文件系统烧录失败
    ) else (
        echo [成功] 文件系统烧录完成
    )
) else (
    echo [跳过] 文件系统烧录 (littlefs.bin 不存在)
)

echo.
echo ========================================
echo   烧录完成！请重启设备。
echo ========================================
pause
