# WorldCupLive-ESP 完整环境安装 + 编译 + 烧录指南

## ⚠️ 当前状态

代码和资源已准备就绪，但**本地缺少编译器**。需要先安装 **Arduino IDE 2.x** 或 **PlatformIO**，才能编译成 `.bin` 文件并烧录到 StickS3。

---

## 方案 A：Arduino IDE 2.x（推荐，最简单）

### 步骤 1：下载 Arduino IDE 2.x

访问官网下载 Windows 安装包：
👉 https://www.arduino.cc/en/software

下载 **Windows Win 10 and newer, 64 bits** 版本，安装到默认路径。

### 步骤 2：安装 ESP32 支持包

打开 Arduino IDE 2.x，按以下步骤操作：

1. 点击 **文件 → 首选项** (File → Preferences)
2. 在 **附加开发板管理器网址** 中输入：
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. 点击 **确定**
4. 点击 **工具 → 开发板 → 开发板管理器**
5. 搜索 `esp32`，找到 **ESP32 by Espressif Systems**
6. 选择版本 `3.1.0` 或更高，点击 **安装**

### 步骤 3：安装库

点击 **项目 → 加载库 → 管理库** (Sketch → Include Library → Manage Libraries)

搜索并安装：
- `M5Unified` by M5Stack（版本 0.1.16 或更高）
- `ArduinoJson` by Benoit Blanchon（版本 7.2.0 或更高）

### 步骤 4：导入项目

1. 把 `WorldCupLive_ESP/` 文件夹**复制到** Arduino IDE 的 sketch 目录：
   ```
   C:\Users\darkn\Documents\Arduino\WorldCupLive_ESP\
   ```
   
2. 打开 Arduino IDE 2.x，点击 **文件 → 打开**，选择 `WorldCupLive_ESP.ino`

3. 确保所有文件都在同一目录下：
   ```
   WorldCupLive_ESP/
   ├── WorldCupLive_ESP.ino
   ├── Config.h
   ├── WiFiManager.h
   ├── MatchAPI.h
   ├── MatchDisplay.h
   ├── AudioManager.h
   ├── AlertManager.h   
   └── InputManager.h
   ```

### 步骤 5：选择开发板

点击 **工具 → 开发板**，选择：
```
ESP32 Arduino → M5StickS3
```

如果列表中没有 M5StickS3，选择：
```
ESP32S3 Dev Module
```

### 步骤 6：分区表设置

点击 **工具 → Partition Scheme**，选择：
```
8MB with spiffs (3MB APP/1.5MB SPIFFS)
```

### 步骤 7：编译和上传

1. 连接 StickS3 到电脑（USB-C）
2. 选择正确的 **COM 端口**（工具 → 端口）
3. 点击 **上传按钮**（→ 箭头图标）

等待编译完成（约 2-5 分钟），固件会自动上传。

### 步骤 8：上传文件系统（资源）

Arduino IDE 默认不支持直接上传 LittleFS。需要安装 **Arduino ESP32 LittleFS 上传插件**：

1. 下载插件：https://github.com/lorol/arduino-esp32fs-plugin/releases
2. 安装到 Arduino IDE 的 tools 目录
3. 点击 **工具 → ESP32 Sketch Data Upload**
4. 等待上传完成（48 张国旗 + 音频 + 动画）

> ⚠️ 注意：Arduino IDE 的 SPIFFS 上传插件可能需要额外配置。如果遇到问题，建议使用 **PlatformIO 方案**。

---

## 方案 B：PlatformIO（推荐，功能完整）

### 步骤 1：安装 VS Code + PlatformIO

1. 下载安装 VS Code：https://code.visualstudio.com/
2. 打开 VS Code，点击左侧扩展图标（或按 `Ctrl+Shift+X`）
3. 搜索 `PlatformIO IDE`，点击 **安装**
4. 重启 VS Code

### 步骤 2：打开项目

1. 点击左侧 PlatformIO 图标（小蚂蚁图标）
2. 点击 **Open Project**
3. 选择 `C:\Users\darkn\Documents\kimi\workspace\WorldCupLive_ESP` 文件夹
4. 点击 **Open**

### 步骤 3：编译固件

点击底部状态栏的 **Build** 按钮（勾图标），或按快捷键 `Ctrl+Alt+B`。

第一次编译会自动下载工具链（约 500MB，需要网络）。

### 步骤 4：上传固件

连接 StickS3，点击 **Upload** 按钮（→ 箭头图标），或按 `Ctrl+Alt+U`。

### 步骤 5：上传文件系统

点击 PlatformIO 左侧菜单的 **Project Tasks → m5sticks3 → Platform → Upload Filesystem Image**，或运行终端命令：

```bash
pio run -t uploadfs
```

---

## 方案 C：使用本地 esptool 烧录（已编译好的 .bin）

如果你已经有编译好的 `.bin` 文件（从其他地方编译或下载），可以使用项目自带的 `flash.bat`：

### 准备文件

将以下文件放入 `firmware/` 目录：

```
firmware/
├── bootloader.bin      # 从编译输出获取
├── partitions.bin      # 从编译输出获取
├── app.bin             # 主固件 (firmware.bin 重命名)
└── littlefs.bin        # 文件系统镜像
```

编译输出位置（PlatformIO）：
```
.pio/build/m5sticks3/
├── bootloader.bin
├── partitions.bin
├── firmware.bin    → 复制到 firmware/app.bin
└── littlefs.bin
```

### 运行烧录

双击 `flash.bat`，按提示操作。

**修改 COM 端口**：
编辑 `flash.bat`，将 `set PORT=COM3` 改为你电脑识别的端口。

查看端口方法：
- 设备管理器 → 端口 (COM & LPT) → 找到 USB-SERIAL CH340 或 CP210x
- 或：打开 Arduino IDE → 工具 → 端口

---

## 🔥 最简快速上手（推荐路径）

| 步骤 | 操作 | 耗时 |
|------|------|------|
| 1 | 下载安装 Arduino IDE 2.x | 5 min |
| 2 | 安装 ESP32 支持包 + 两个库 | 10 min |
| 3 | 复制项目到 Arduino 目录 | 1 min |
| 4 | 连接 StickS3，选择开发板和端口 | 2 min |
| 5 | 点击上传 | 5 min（编译）+ 1 min（上传） |
| **合计** | | **~25 min** |

---

## 常见问题

### Q1: 编译报错 "M5Unified not found"
**解决**：确保在库管理器中正确安装了 `M5Unified`。

### Q2: 上传失败 "Failed to connect to ESP32"
**解决**：
- 按住 StickS3 的 **BOOT 键**不放
- 点击 Arduino IDE 上传按钮
- 看到 "Connecting..." 时松开 BOOT 键

### Q3: 文件系统上传失败
**解决**：使用 PlatformIO 方案，或安装 LittleFS 上传插件。

### Q4: 屏幕不显示
**解决**：确认选择了正确的开发板（M5StickS3 或 ESP32S3 Dev Module），确认分区表为 8MB。

---

## 资源已就绪，等你编译！

所有代码和资源已放在：
```
C:\Users\darkn\Documents\kimi\workspace\WorldCupLive_ESP\
```

安装好编译环境后，直接打开项目，上传即可！⚽🎉
