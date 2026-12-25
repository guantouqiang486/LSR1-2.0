# LSR1

**ESP32-S3 + VL53L8CX 的体距感应控制器**：用 ToF 测量身体到设备的距离，把位移映射成 TCode L0 输出；带 1.54" ST7789 状态屏、RGB 状态灯，以及 ESP32 的 **Web Hub** 调参控制端（配置热点 + 路由器 WiFi 站模式）。支持 **USB 串口 / WiFi UDP / 蓝牙 BLE** 三种 TCode 传输方式。另附可 3D 打印的两件式外壳。

![LSR1 Web Hub 界面预览（模拟遥测数据）](webhub/renders/webhub_desktop_preview.png)

> 上图为模拟遥测数据的界面预览；真实设备截图（路由器 SSID 已遮蔽）见
> [webhub/renders/webhub_desktop_live.png](webhub/renders/webhub_desktop_live.png)。

## 功能

- **VL53L8CX ToF**：4×4 分区；网页可调 **1–60 Hz 侦测速率（默认 30 Hz）** 并显示实测帧率；按最近连通簇的中位距离计算身体位置，带 EMA 平滑。
- **TCode L0 输出（单极性 0–9999）**：**最小行程距离就是零位（L0=0）**，最小行程 + 总行程为 L0=9999；改最小行程，零位跟着平移。支持自定义总行程、检测上下限、EMA、首次自动取零与暂停归零。默认总行程 **7.5 cm**、检测上限 **13 cm**、EMA **0.35**。
- **三种 TCode 传输方式**：USB 串口（默认开启，115200 波特，`L0xxxx\r\n`）、WiFi UDP（ESP32 作为 2.4 GHz 站连接路由器后发送，目标 IP/端口可改）、蓝牙 BLE（设备名 `LSR1`，Nordic UART Service TX 通知）。串口/BLE/UDP 可独立开关；同一 BusDriver 的 UDP 端口不要同时接 WiFi 与 BLE 两路。
- **板载状态屏**：1.54" ST7789 240×240，显示 `LSR1`、距离、L0、分区状态；主循环与屏幕刷新分核运行，屏幕绘制不拖慢 ToF 采样。
- **Web Hub**：`LSR1-Hub` 配置热点（`http://192.168.4.1`）始终保留；在网页的 **路由器 WiFi** 面板扫描 2.4 GHz 网络、保存密码并连接，连接后页首显示设备新 IP，同一个 Hub 也可从路由器 LAN 访问。面板的 **“关闭路由器 WiFi”/“开启路由器 WiFi”** 按钮可断开/恢复 STA：关闭后停止自动重连并暂停 WiFi UDP，但保留 WiFi 密码和配置热点，重启后仍保持关闭状态。看实时距离/曲线、调最小行程(零位)、ToF 侦测速率和其它参数、立即归零、暂停/继续、恢复默认；含 **WiFi UDP / 蓝牙 BLE** 输出开关与状态计数；参数存 ESP32 NVS。
- **物理按键**：BOOT 短按立即归零，长按约 1.3 s 暂停/继续；板载 WS2812 RGB 状态灯。
- **3D 打印外壳**：110 × 50 × 50 mm，2.4 mm 壁厚；卡槽固定 ESP32-S3，前壁固定 VL53L8CX 并开光学窗，内部有 5 槽理线梳和走线空间。

## 仓库结构

```text
LSR1/
├─ README.md                        本文件
├─ firmware/
│  ├─ LSR1/                         Arduino sketch（完整可编译）
│  │  ├─ LSR1.ino                   主固件
│  │  ├─ config.h                   引脚、量程、Web Hub 热点等配置
│  │  ├─ distance_tracker.h/.cpp    ToF 有效分区 → 身体距离
│  │  ├─ web_hub.h                  Web API / NVS / 路由器 STA 扫描连接 / 运行时 UDP 配置
│  │  ├─ ble_link.h                 BLE NUS TX 通知（LSR1，随 ToF 帧率输出 TCode）
│  │  ├─ web_ui.html                网页前端源码
│  │  └─ web_ui_html.h              生成的 PROGMEM 头文件
│  ├─ prebuilt/
│  │  ├─ LSR1_webhub_v1_merged.bin  完整镜像，烧录地址 0x0
│  │  └─ LSR1_webhub_v1_app.bin     应用镜像，烧录地址 0x10000
│  └─ tools/gen_web_header.py       HTML → 头文件
├─ tools/
│  ├─ ble_bridge.py                  PC 端 BLE → UDP 桥（bleak）
│  └─ udp_probe.py                   WiFi UDP 接收诊断脚本
├─ requirements.txt                  Python 依赖（bleak）
├─ webhub/
│  ├─ README.md                     连接、参数、接口、烧录与测试记录
│  └─ renders/                      实机/预览/手机截图
├─ enclosure/
│  ├─ README.md                     外壳尺寸、结构、BOM、打印与装配
│  ├─ LSR1_enclosure.scad           OpenSCAD 参数化源码
│  ├─ make_design_sheet.py          设计总图生成脚本（Pillow）
│  ├─ stl/                          底壳 / 顶盖 STL
│  └─ renders/                      设计总图与 3D 预览
└─ SHA256SUMS.txt                   固件与主要文件校验和
```

## 快速开始

### 1. 烧录固件（可选）

预编译固件已在对应的 ESP32-S3 N16R8 硬件上验证。要重新烧录，在仓库根目录用 `esptool`：

```powershell
# 只更新应用区（0x10000，保留现有 NVS 内容）
esptool --chip esp32s3 --port COM3 --baud 921600 `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 firmware/prebuilt/LSR1_webhub_v1_app.bin

# 或整片烧录 bootloader + 分区 + app（0x0，会重置 NVS）
esptool --chip esp32s3 --port COM3 --baud 921600 `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x0 firmware/prebuilt/LSR1_webhub_v1_merged.bin
```

编译环境：Arduino ESP32 core 3.3.12，库用 STM32duino VL53L8CX 2.1.0、Adafruit ST7735 and ST7789 Library 1.12.0、Adafruit GFX Library 2.0.1、Adafruit BusIO 1.17.4。FQBN：

```
esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB
```

### 2. 连接 Web Hub 并接入路由器

1. 手机/电脑 WiFi 连接 **`LSR1-Hub`**（**无需密码的开放热点**，2.4 GHz）。
2. 浏览器打开 **http://192.168.4.1/**。没有连路由器时也可以在这里看遥测和调参。
3. 展开 **“路由器 WiFi · 扫描并连接”**，点“扫描附近 WiFi”，选择一个 **2.4 GHz** 网络并输入密码，点“保存并连接”。ESP32-S3 只支持 2.4 GHz：双频路由器只能选其 2.4G SSID；5G SSID 不会出现在扫描列表中。设备保存凭据后会自己重连，重启后也保持。
4. 连接成功时页首显示 `路由器已连 · <SSID> · IP`，在同一路由器 WiFi 下也可以访问 `http://<设备IP>/`。设备屏幕底行同时显示 AP 和 STA 地址；**`LSR1-Hub` 配置热点会一直保留为备用**，所以即使切到别的网络，也能用 `http://192.168.4.1/` 重新配置。不想连路由器时点 **“关闭路由器 WiFi”**，之后可在同一位置点 **“开启路由器 WiFi”** 重连已保存的网络。
5. 扫描会短暂占用射频，`LSR1-Hub` 可能在扫描时掉线几秒。重连热点（或等系统自动恢复）后，已打开页面会自动继续获取扫描结果。

可以看距离、L0、有效分区、最小行程/零位、历史曲线；调最小行程(零点)、总行程、检测上下限、EMA、首次自动取零、**ToF 侦测速率**、丢失判定等；点“保存并应用”才写入 NVS。详细说明见 [webhub/README.md](webhub/README.md)。

### 3. TCode 接 BusDriver

- **USB 串口**（默认）：把板子 USB-UART 识别出的 COM 口选给 BusDriver，波特率 **115200**，Values source = Serial。固件按 `L0xxxx\r\n` 输出（含 CRLF）。
- **WiFi UDP**：先按上面的步骤让 LSR1 连上 **2.4 GHz 路由器 WiFi**；电脑接入同一路由器（有线或 2.4G/5G 均可）。在 Web Hub 的“无线 TCode 输出”里勾选 WiFi UDP 并保存。默认 `udpHost=auto`，设备按当前 STA 地址自动取路由器子网广播（例如 `192.168.5.255`）；若广播被拦或出现重复帧，把 `udpHost` 改成电脑的局域网 IP（`ipconfig` 中 WLAN 的 IPv4）。在 BusDriver 里选 Values source = Udp、Port 填 8889，点 Start Udp。`udpBound=1` 且 `udpPackets` 在增长表示设备在发；收不到时再查 Windows 防火墙是否允许 VaM/接收程序接收 UDP 8889。
- **蓝牙 BLE**：Web Hub 里 BLE 输出默认已开（设备名 `LSR1`）。电脑装 Python 3.10+ 后：

  ```powershell
  python -m pip install -r requirements.txt
  python tools/ble_bridge.py
  ```

  脚本会扫描 `LSR1`、订阅 Nordic UART Service TX，并把每条 TCode 转发到本机 UDP `127.0.0.1:8889`（`--udp-host` / `--udp-port` 可改）；BusDriver 保持 Udp、端口 8889。ESP32-S3 只有 BLE、没有经典蓝牙 SPP 虚拟串口，所以走蓝牙时用这个桥接脚本。也可以不做桥接，用手机 nRF Connect 等 BLE 工具订阅 TX 直接看 `L0xxxx`。BLE 不需要配对。
- WiFi UDP 与 BLE 桥接都是给 BusDriver 的 **Udp 8889** 输入：接同一个 BusDriver 时只启用其中一种无线转发即可，否则可能收到重复帧。USB 串口可以一直保留。
- 旧的编译期 `TCODE_USE_UDP`（固定 Station 模式）仍保留在 `config.h`，但默认用 Web Hub 的运行时 WiFi UDP；不要同时启用两套 UDP。
- 只使用 L0 位置轴（单极性：最小行程 0 → 最大行程 9999）；R0 / 陀螺仪旋转未实现。L0 方向由映射决定，也可在 BusDriver 的 L0 Direction 里调整物理轴映射。

## 硬件与引脚

| 器件 | 型号 / 尺寸 | 连接 |
|---|---|---|
| 控制器 | ESP32-S3 N16R8，YD-ESP32-S3 / ESP32-S3-DevKitC-1 兼容 44 针板，PCB 57.15×27.94 mm | USB-C 供电 / 下载，另带 CH343P UART |
| 传感器 | VL53L8CX，常见 33.4×10.2 mm 模块（安装孔距 28 mm） | I2C：SDA GPIO4，SCL GPIO5，LPn GPIO2；NCS 悬空/下拉，SPI_I2C_N→GND |
| 状态屏 | 1.54" ST7789 240×240，8 针 SPI | SCL GPIO12，SDA GPIO11，CS GPIO10，DC GPIO9，RST GPIO8，BL GPIO7 |
| RGB 状态灯 | 板载 WS2812 | GPIO48 |
| 用户按键 | 板载 BOOT | GPIO0；短按归零，长按 1.3 s 暂停/继续 |
| 无线 | ESP32-S3 内置 WiFi 2.4 GHz + BLE | WiFi AP+STA：配置热点 `LSR1-Hub` + 路由器站模式（仅 2.4 GHz）；BLE 外设名 `LSR1`（NUS TX notify，无经典 SPP） |

完整引脚、阈值与编译配置见 [firmware/LSR1/config.h](firmware/LSR1/config.h)。
注意：BOOT 按键不要在上电时按住（会进入 ROM 下载模式）；上电后再按。

## 外壳

按 [enclosure/README.md](enclosure/README.md) 打印，**STL 不缩放**：

- 成品外形 **110 × 50 × 50 mm**，侧壁/底板/顶盖 2.4 mm，竖边圆角 R6。
- ESP32-S3 沉入式定位卡座：内腔 57.75×28.54 mm，座面 Z=4.8，四周 0.3 mm 间隙；不依赖板上安装孔。
- VL53L8CX 前壁立柱：2 个 M2 自攻孔（28 mm 孔距，Z=28），前光学窗 18×8.5 mm，带浅凹装饰圈。
- 尾部两个 USB-C 窗；顶盖有 RST/BOOT 针孔、RGB 观察窗和 5 条散热槽。
- 内部 5 槽传感器理线梳 + 前舱走线空间。
- 建议 PETG、0.4 mm 喷嘴、0.2 mm 层高，底壳/顶盖均**无需支撑**直接打印。
- 紧固件：4 × M3×12 沉头自攻（顶盖）+ 2 × M2×5 自攻（传感器）。

![LSR1 外壳设计总图](enclosure/renders/design_sheet.png)

## 已验证内容

- 固件由 Arduino ESP32 core 3.3.12 编译通过（路由器 WiFi 开关 + STA + 扫描 + ToF 速率调试最终版 `Sketch uses 1362739 bytes (43%)`、全局变量 55880 bytes (17%)）；esptool 写入应用区 0x10000 后校验 `Hash of data verified`。
- **ToF 速率实测（4×4固定）**：`tofHz=15` → 4 s 60 帧、中位 66.53 ms；`tofHz=60` → 4 s 230 帧、中位 17.39 ms（约 57.5 Hz）；回到默认 `30` → 4 s 117 帧、中位 34.28 ms。网页 `tofAppliedHz` 与实际串口节奏一致，`tofMeasuredHz` 显示实测约 15.0 / 57.7 / 29.3 Hz。
- **路由器 STA 实测**：通过 Web Hub 保存 2.4 GHz WPA2 路由器凭据后，设备自动获取 `192.168.5.67`（RSSI 约 -52 dBm）；主机在 `192.168.5.66/24` 下可 ping 并访问 `/api/status` 与 Web Hub。DTR 复位后 `uptime=5` 时自动重连 `staState=connected`，同一 IP、`tof=30 Hz`、`udpBound=1`、`udpErrors=0` 均恢复；WiFi 凭据、tofHz、udpHost=auto 和最小行程设置都跨重启保留。
- **WiFi 扫描实测**：异步扫描返回 37 个网络，包含 2.4 GHz 目标路由器；实际点击网页“扫描附近 WiFi”后射频暂停约 9 s（`LSR1-Hub` 与 STA 连接短暂中断），随后页面自动恢复并显示 36 个可选项、无 JS 异常。ESP32-S3 全系列仅 2.4 GHz，5 GHz 路由器 SSID 不会出现。
- **路由器 WiFi 开关实测**：点“关闭路由器 WiFi” → `staState=disabled, staEnabled=0, staIp=""`，`udpBound=0`，`udpPackets` 在 3 s 内保持 117→117；`LSR1-Hub` 仍可访问，BLE 广播和 ToF 29.2 Hz 继续。DTR 复位后仍为 disabled、UDP 仍暂停；再点“开启路由器 WiFi” → 数秒内回到 `staState=connected, staIp=192.168.5.67, udpBound=1`，2 s 内 UDP 计数 6→66（约 30/秒）。实际网页按钮完成 开启→连接→关闭→再开启 循环并同步更新文字，无 JS 异常。
- **单极性行程映射实测**（`fd≈348.5 mm`）：`minStroke=30 cm, stroke=7.5 cm` → `zeroDist=300 mm, L0=6263`；最小行程改 32 cm → `zeroDist=320 mm, L0=3468`；`stroke=15 cm` 时按比例变化；`minStroke=40 cm > fd` → `L0=0`。零位随最小行程立即平移。
- **最小行程持久化**：设置 `minStroke=40 cm, stroke=15 cm, detectMax=100 cm` 后经 DTR 复位仍保持 `zeroDist=400 mm, zero=1, L0=0`，说明零位已写入 `lsr1cfg`。随后恢复其它默认（7.5cm / 13cm / 0.35）并设最小行程 4.0cm；设备最终 `zero=1, zeroDist=40 mm, armed=1, L0=0`。
- 配置热点 `LSR1-Hub` 现在是**无密码开放 AP**：用全新的无密钥 Windows profile 直接连接成功，`netsh wlan show interfaces` 显示 `Authentication: Open`、`Cipher: None`；连接后可访问 `/`（`LSR1 · Web Hub`）和 `/api/status`。重启后 AP 仍为开放、路由器 STA 自动重连，`udp/ble/tof/minStroke` 设置保留。
- 网页调参：EMA 0.35→0.42 保存并读回成功；暂停/继续、恢复默认、归零的动作和 NVS 持久化已验证。
- **BLE**：PC 可扫描到 `LSR1` 并连接 Nordic UART Service，订阅 TX 收到 30 Hz 的 `L0xxxx\r\n`；`bleEnabled=0` 时停止广播、`=1` 时恢复。
- **BLE 桥接**：`tools/ble_bridge.py` 转发 534 帧到本机 UDP，同时 `tools/udp_probe.py` 收到 534 帧，端到端成功。
- **WiFi UDP 路由器端到端**：STA 连接后设置 `udpEnabled=1`、`udpHost=auto`，`udpTarget` 解析为 `192.168.5.255`；`udpPackets` 约 30/秒递增、`udpErrors=0`。PC 上 UDP 监听收到来自 `192.168.5.67:8888` 的 `L0xxxx\r\n`；改 unicast 到 PC IP `192.168.5.66` 后 4.03 s 收到 118 帧（29.5 fps）。`auto` 广播也能收到；个别 Windows 驱动可能把广播帧交付两次，同值时用 BusDriver 无影响，要最干净可填电脑 IP。
- 最终设备状态：`staEnabled=1`，已连接 2.4 GHz 路由器，`udpEnabled=1, udpHost=auto, udpPort=8889`，`tofHz=30`, `minStrokeCm=4.0`, `zeroDist=40 mm`, `zero=1`, `BLE 开启`；`restore defaults` 会恢复参数默认值但不会清除路由器 WiFi 凭据/开关状态和最小行程。UDP 接收端未监听或扫描切换时 `udpErrors` 可能累计。
- 外壳 STL 经 CGAL / 射线与点包含检查：单连通、闭合、每个边恰被两个三角面共用，开孔和配合间隙符合设计尺寸。

实测记录详见 [webhub/README.md](webhub/README.md) 与 [enclosure/README.md](enclosure/README.md)。

## 说明

- 默认总行程以 L0 的 0–9999 为映射范围；它表示从最小行程(零位)到最大行程的距离跨度，不会驱动步进电机。
- `distance` 是 ToF 到身体的距离；不是卷尺读数。**最小行程距离就是零位（L0=0）**，它是可编辑、掉电保留的参数；改它零位随之移动。请保证检测范围覆盖最小行程到最大行程（`detectMaxCm ≥ minStrokeCm + strokeCm`）。
- 配置热点 `LSR1-Hub` 默认是**无密码开放 AP**，能连上的人都能访问 Web Hub 并修改参数；请只在可信环境使用，或在 [config.h](firmware/LSR1/config.h) 里把 `WEB_HUB_PASS` 设为至少 8 位的 WPA2 密码以重新加锁。
- 未内置电池；由 USB-C 供电。外壳以“传感器 + 控制器”为主，没有屏幕安装位/屏幕窗。
- 本仓库未附带开源许可证；如要公开分发，请先按需要添加 LICENSE。
