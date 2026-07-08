# WorldCupLive-ESP 一键编译脚本 (PowerShell)
# 用法: 右键"使用 PowerShell 运行" 或在 PowerShell 中执行 .\build.ps1

param(
    [string]$Port = "COM3"
)

$ErrorActionPreference = "Stop"
$ProjectDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
Set-Location $ProjectDir

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "   WorldCupLive-ESP 编译与烧录" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 检测编译工具
$PioPath = $null
$ArduinoCliPath = $null

# 常见 PlatformIO 安装路径
$possiblePioPaths = @(
    "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe",
    "$env:LOCALAPPDATA\Programs\Python\Python311\Scripts\pio.exe",
    "$env:LOCALAPPDATA\Programs\Python\Python312\Scripts\pio.exe",
    "pio"
)

foreach ($path in $possiblePioPaths) {
    if (Test-Path $path -or (Get-Command $path -ErrorAction SilentlyContinue)) {
        $PioPath = $path
        break
    }
}

# 常见 Arduino CLI 路径
$possibleArduinoPaths = @(
    "$env:ProgramFiles\Arduino CLI\arduino-cli.exe",
    "$env:LOCALAPPDATA\Programs\Arduino CLI\arduino-cli.exe",
    "$env:USERPROFILE\bin\arduino-cli.exe",
    "arduino-cli"
)

foreach ($path in $possibleArduinoPaths) {
    if (Test-Path $path -or (Get-Command $path -ErrorAction SilentlyContinue)) {
        $ArduinoCliPath = $path
        break
    }
}

Write-Host "PlatformIO 路径: $PioPath" -ForegroundColor Gray
Write-Host "Arduino CLI 路径: $ArduinoCliPath" -ForegroundColor Gray
Write-Host ""

# 检查项目文件
if (-not (Test-Path "platformio.ini")) {
    Write-Host "[错误] 找不到 platformio.ini" -ForegroundColor Red
    Write-Host "请确保此脚本放在项目根目录。" -ForegroundColor Red
    pause
    exit 1
}

# 检查资源文件
$requiredFiles = @(
    "data/flags/mexico.bmp",
    "data/flags/brazil.bmp",
    "data/flags/france.bmp",
    "data/boot/frame_01.bmp",
    "data/audio/goal_short.wav",
    "data/teams.json",
    "data/config.json"
)

$missingFiles = @()
foreach ($file in $requiredFiles) {
    if (-not (Test-Path $file)) {
        $missingFiles += $file
    }
}

if ($missingFiles.Count -gt 0) {
    Write-Host "[警告] 以下资源文件缺失:" -ForegroundColor Yellow
    foreach ($f in $missingFiles) { Write-Host "  - $f" -ForegroundColor Yellow }
}

# ============ 使用 PlatformIO 编译 ============
if ($PioPath) {
    Write-Host "[1/4] 使用 PlatformIO 编译固件..." -ForegroundColor Green
    & $PioPath run
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[错误] 编译失败" -ForegroundColor Red
        pause
        exit 1
    }
    
    Write-Host "[2/4] 构建文件系统镜像..." -ForegroundColor Green
    & $PioPath run -t buildfs
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[错误] 文件系统构建失败" -ForegroundColor Red
        pause
        exit 1
    }
    
    # 创建 firmware 输出目录
    New-Item -ItemType Directory -Force -Path "firmware" | Out-Null
    
    # 复制编译输出
    $buildDir = ".pio/build/m5sticks3"
    if (Test-Path "$buildDir/bootloader.bin") {
        Copy-Item "$buildDir/bootloader.bin" "firmware/" -Force
        Copy-Item "$buildDir/partitions.bin" "firmware/" -Force
        Copy-Item "$buildDir/firmware.bin" "firmware/app.bin" -Force
    }
    if (Test-Path "$buildDir/littlefs.bin") {
        Copy-Item "$buildDir/littlefs.bin" "firmware/" -Force
    }
    
    Write-Host "[3/4] 固件文件已复制到 firmware/ 目录" -ForegroundColor Green
    Write-Host ""
    
    # 询问是否上传
    Write-Host "是否上传到设备? (Y/n)" -ForegroundColor Yellow -NoNewline
    $response = Read-Host
    if ($response -eq "Y" -or $response -eq "y" -or $response -eq "") {
        Write-Host "[4/4] 上传固件..." -ForegroundColor Green
        & $PioPath run -t upload --upload-port $Port
        
        Write-Host "上传文件系统资源..." -ForegroundColor Green
        & $PioPath run -t uploadfs --upload-port $Port
    }
} 
# ============ 使用 Arduino CLI 编译 ============
elseif ($ArduinoCliPath) {
    Write-Host "[注意] 使用 Arduino CLI 编译..." -ForegroundColor Green
    Write-Host "(PlatformIO 项目需要手动转换，建议优先使用 PlatformIO)" -ForegroundColor Yellow
    
    # 需要额外配置 Arduino CLI 的板子和库
    # 这里仅提供参考命令
    Write-Host ""
    Write-Host "Arduino CLI 编译命令参考:" -ForegroundColor Cyan
    Write-Host "  arduino-cli compile --fqbn m5stack:esp32:m5stack_sticks3 WorldCupLive_ESP" -ForegroundColor Gray
    Write-Host "  arduino-cli upload --fqbn m5stack:esp32:m5stack_sticks3 -p $Port WorldCupLive_ESP" -ForegroundColor Gray
    Write-Host ""
    Write-Host "请手动运行以上命令。" -ForegroundColor Yellow
}
else {
    Write-Host "[错误] 未找到 PlatformIO 或 Arduino CLI" -ForegroundColor Red
    Write-Host "请确保已安装 PlatformIO Core 或 Arduino CLI 并添加到 PATH。" -ForegroundColor Red
    pause
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "   编译完成!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "firmware/ 目录包含:"
Get-ChildItem "firmware/" -ErrorAction SilentlyContinue | ForEach-Object { Write-Host "  - $($_.Name)" -ForegroundColor Gray }
Write-Host ""
Write-Host "使用 flash.bat 烧录 (需要 esptool)" -ForegroundColor Cyan
Write-Host ""

pause
