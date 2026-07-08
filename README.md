# WorldCupLive-ESP 编译与烧录指南

## 项目结构

```
WorldCupLive_ESP/
├── WorldCupLive_ESP.ino    # 主程序
├── Config.h                # 配置与引脚定义
├── WiFiManager.h           # WiFi 管理 + AP 配网
├── MatchAPI.h              # API 轮询 + JSON 解析
├── MatchDisplay.h          # 屏幕渲染 + 国旗显示
├── AudioManager.h          # ES8311 音频播放
├── AlertManager.h          # 振动马达控制
├── InputManager.h          # 按键处理
├── platformio.ini          # PlatformIO 构建配置
├── flash.bat               # 一键烧录脚本 (Windows)
├── data/                   # LittleFS 资源目录
│   ├── flags/              # 48 张国旗 (40x30 BMP)
│   ├── boot/               # 6 帧开机动画 (135x240 BMP)
│   ├── audio/              # 4 个音频 (WAV 22050Hz 8-bit mono)
│   ├── teams.json          # 球队映射表
│   └── config.json         # 设备配置
└── firmware/               # 编译输出 (需要手动创建)
```

---

## 环境准备

### 1. 安装 VS Code + PlatformIO

1. 下载安装 [VS Code](https://code.visualstudio.com/)
2. 安装 PlatformIO 扩展 (`ext:platformio.platformio-ide`)
3. 重启 VS Code

### 2. 安装 M5Stack 驱动 (Windows)

如果使用 USB 连接 StickS3，需要安装 [CP210x 驱动](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers) 或设备自带的驱动。

### 3. 连接设备

用 USB-C 线连接 StickS3 到电脑，确认设备管理器中出现 COM 端口。

---

## 编译固件

### 方式一：PlatformIO (推荐)

```bash
# 打开项目目录
cd WorldCupLive_ESP

# 编译固件
pio run

# 编译文件系统镜像
pio run -t buildfs

# 上传固件到设备
pio run -t upload

# 上传文件系统到设备
pio run -t uploadfs

# 查看串口日志
pio device monitor
```

### 编译输出位置

编译成功后，固件文件在：
`.pio/build/m5sticks3/firmware.bin`

文件系统镜像在：
`.pio/build/m5sticks3/littlefs.bin`

### 方式二：Arduino IDE

1. 安装 **Arduino ESP32 3.x** 支持包
2. 安装库：`M5Unified`, `ArduinoJson`
3. 选择板子：`M5StickS3` 或 `ESP32S3 Dev Module`
4. 分区表选择：`8MB with spiffs`
5. 编译并上传

---

## 烧录固件

### 方法一：PlatformIO 一键上传 (推荐)

```bash
pio run -t upload        # 上传固件
pio run -t uploadfs      # 上传文件系统 (资源)
```

### 方法二：本地 esptool 烧录

如果已经编译好了固件，使用项目根目录的 `flash.bat`：

```bash
# 1. 将编译好的文件复制到 firmware/ 目录
mkdir firmware
copy .pio\build\m5sticks3\bootloader.bin firmware\
copy .pio\build\m5sticks3\partitions.bin firmware\
copy .pio\build\m5sticks3\firmware.bin firmware\app.bin
copy .pio\build\m5sticks3\littlefs.bin firmware\

# 2. 运行烧录脚本
flash.bat
```

> 修改 `flash.bat` 中的 `PORT` 变量为你的 COM 端口（如 COM3、COM4）。

### 烧录地址说明

| 文件 | 地址 | 说明 |
|------|------|------|
| bootloader.bin | 0x0 | 引导程序 |
| partitions.bin | 0x8000 | 分区表 |
| app.bin | 0x10000 | 主固件 |
| littlefs.bin | 0x410000 | 文件系统 (LittleFS) |

---

## 首次使用

### 1. 开机

设备上电后显示 **美加墨世界杯开机动画**（2-3秒），然后尝试连接 WiFi。

### 2. 首次配网

- 如果未保存 WiFi 信息，设备自动进入 **AP 模式**
- 屏幕显示热点名称：`WorldCupLive-ESP-XXXX`
- 密码：`12345678`
- 手机连接该热点，浏览器访问 `192.168.4.1`
- 输入你的 WiFi 名称和密码，提交后设备自动重启

### 3. 正常使用

- 设备每 **10 秒** 轮询 API 更新比赛数据
- 屏幕显示：双方国旗、队名、比分、进球者、比赛时间
- **侧键短按**：切换比赛（同时多场比赛时）
- **按键 A 短按**：手动刷新 / 唤醒屏幕
- **按键 B 短按**：重置比分记忆
- **按键 B 长按**：重启设备
- **10 秒无操作**：自动熄屏，任意按键唤醒

### 4. 进球反馈

- 检测到比分变化 → 屏幕闪烁黄色/红色 + **振动** + **短哨声**
- 半场结束 → **长哨声**
- 终场结束 → **长哨声 + 振动**

---

## 故障排查

| 问题 | 解决方案 |
|------|---------|
| 编译失败，找不到 M5Unified | 在 platformio.ini 中确认 `lib_deps` 包含 `M5Unified` |
| 上传失败，端口错误 | 修改 `platformio.ini` 中的 `upload_port` 或 `flash.bat` 中的 `PORT` |
| 屏幕不显示 | 确认 M5Unified 版本 >= 0.1.16，支持 StickS3 |
| 国旗不显示 | 确认已上传文件系统 (`pio run -t uploadfs`) |
| 音频不播放 | 确认 ES8311 驱动正确初始化，音频文件在 `/audio/` 目录 |
| 无法连接 WiFi | 长按按键 B 重启，重新进入 AP 配网模式 |
| 串口乱码 | 确认波特率 115200，换行符设置为 LF |

---

## 技术规格

| 参数 | 值 |
|------|-----|
| 硬件 | M5StickS3 (ESP32-S3-PICO-1-N8R8) |
| 屏幕 | 1.14" LCD, 135×240 |
| Flash | 8MB |
| PSRAM | 8MB |
| 音频 | ES8311 + AW8737 功放 |
| 文件系统 | LittleFS (3MB) |
| 框架 | Arduino + M5Unified |
| 轮询间隔 | 10 秒 |
| 熄屏时间 | 10 秒 |

---

## 开发里程碑回顾

| 阶段 | 状态 |
|------|------|
| M1 资源生成 | ✅ 48 国旗 + 6 帧动画 + 4 音频 |
| M2 开发环境 | ✅ PlatformIO 配置 |
| M3 文件系统 | ✅ LittleFS 资源加载 |
| M4 WiFi + 配网 | ✅ WiFiManager + AP 模式网页 |
| M5 API 轮询 | ✅ HTTP + JSON 解析 |
| M6 界面渲染 | ✅ 国旗 + 比分 + 文字 |
| M7 进球检测 | ✅ 振动 + 哨声 |
| M8 比赛切换 | ✅ 侧键切换多场比赛 |
| M9 熄屏/唤醒 | ✅ 10秒熄屏 + 按键唤醒 |
| M10 打包烧录 | ✅ flash.bat + 一键烧录 |

---

**项目完成！** 🎉⚽
