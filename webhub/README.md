# LSR1 · Web Hub 控制端 v1

ESP32-S3 的 Web Hub 同时支持 **自建配置热点（AP）** 与 **连接路由器 WiFi（STA）**。
设备可以扫描并连接 2.4 GHz 路由器；连接后既能在同一个局域网用设备 IP 访问，也保留 `LSR1-Hub` 配置热点备用。
可以在手机/电脑浏览器里**调行程、调检测/滤波参数、调 ToF 侦测速率、看实时距离和 L0**。
除了 USB 串口（COM 口）的 TCode，还可以在网页里开启沿路由器 LAN 发送的 **WiFi UDP** 与 **蓝牙 BLE** 无线输出。

![Web Hub 界面预览（模拟遥测数据）](renders/webhub_desktop_preview.png)

> 上图是使用模拟遥测数据生成的界面预览，方便展示有目标时的完整界面。
> 真实设备截图见 `renders/webhub_desktop_live.png`，手机实机截图见
> `renders/webhub_mobile_live.png`；这两张实机图已把连接的路由器 SSID 遮蔽。

## 怎么连

1. 手机或电脑打开 WiFi，直接连接热点 **`LSR1-Hub`**（**无密码开放热点**，2.4 GHz）。
2. 浏览器打开 **`http://192.168.4.1/`**。设备即使还没联网也能在这里调参。
3. 展开 **“路由器 WiFi · 扫描并连接”**，点“扫描附近 WiFi”，选择一个 **2.4 GHz** 网络并输入密码，点“保存并连接”。ESP32-S3 只支持 2.4 GHz，5 GHz SSID 不会出现在扫描列表中。
4. 连接后页首会显示 `路由器已连 · <SSID>` 以及 `IP <地址>`；同一路由器下的设备/手机可用 `http://<设备IP>/` 打开同一个 Web Hub。板载屏幕底行同时显示 AP 与 STA 地址。
5. `LSR1-Hub` 配置热点始终保留。若换到别的 WiFi 或 WiFi 临时不可用，仍可连它回到 `http://192.168.4.1/` 重新配置。
6. 扫描会短暂占用射频，`LSR1-Hub` 或当前 STA 连接可能中断约 10 秒。重连热点（或等系统自动恢复）后，已开页会自动继续取回扫描结果。路由器凭据只存在设备 NVS `lsr1cfg`，不写入本仓库。
7. 面板中的 **“关闭路由器 WiFi”** 会断开路由器、停止自动重连并让 WiFi UDP 自动暂停；WiFi 凭据和配置热点仍保留。按钮随后变成 **“开启路由器 WiFi”**，点击会用原密码重连；这个开关状态重启后仍保持。

> `LSR1-Hub` 当前为 **开放 AP（无密码）**，附近任何设备都可连接并打开 Web Hub 改参数，请只在可信环境使用。
> 如需加锁，可在 `config.h` 把 `WEB_HUB_PASS` 设为至少 8 位的密码重新启用 WPA2；见下面的“源码 / 想改热点名或密码”。

## 页面能做什么

- **实时监测**
  - 滤波后的距离（mm）和原始距离（mm）；原始值在距离数字下方小字里
  - L0 当前值和 0–9999 彩色进度条
  - 状态：`TRACKING / HOLD STILL / PAUSED / OUT OF RANGE / TOF FAIL`
  - 当前有效分区数（0–16）、最小行程/零位、目标更新年龄、已连接热点的设备数
  - 距离历史曲线（EMA 距离、原始距离、零点虚线）和 L0 历史曲线
  - 页面每 200 ms 自动刷新，顶部显示在线状态
- **参数调整**（改完点“保存并应用”，存入 ESP32 NVS，掉电保留）
- **路由器 WiFi**：异步扫描 2.4 GHz 网络列表、手动输入/点选 SSID、密码框、保存并连接、忘记；**“关闭路由器 WiFi”/“开启路由器 WiFi”** 按钮可断开或恢复 STA（保留密码，关闭后状态与开关状态都持久化）；状态徽章显示连接中/已连接（含 IP、信号）/失败/已关闭
- **ToF 侦测速率**：固定 4×4，网页滑块可调 1–60 Hz；徽章同时显示设定值、已应用值和实测帧率
- **立即归零 / 暂停继续 / 恢复默认**三个动作按钮
- **无线 TCode 输出**：WiFi UDP 开关、UDP 目标 IP/端口、蓝牙 BLE 开关；页面显示 `WiFi UDP 已发 N包`、`BLE 广播中/已连接/通知 N条` 等实时状态
- 桌面端和 390 px 手机宽度均已适配

### 可调参数

| 参数 | 默认 | 网页范围 | 作用 |
|---|---:|---:|---|
| **最小行程（零点）** `minStrokeCm` | 初始 4.0 cm | 0–100 cm | **L0=0 对应的距离**。改它，零位随之平移并保存；也可用“立即归零”取当前距离。数值需小于检测上限 |
| 总行程 `strokeCm` | 7.5 cm | 0.5–30 cm | 从最小行程(L0=0)到最大行程(L0=9999)的完整跨度；最大行程距离 = `minStrokeCm + strokeCm` |
| 检测上限 `detectMaxCm` | 13 cm | 3–100 cm | 超过此距离不算目标；保留上一次 L0。应至少覆盖到 `minStrokeCm + strokeCm` |
| 距离平滑 EMA `ema` | 0.35 | 0.05–1.0 | 越小越平滑但更慢；1 = 不平滑 |
| **ToF 侦测速率** `tofHz` | 30 Hz | 1–60 Hz | 固定 4×4；默认 30 Hz。保存后立即停/启测距并采用新速率，页面显示实际回读速率 |
| 首次自动取零 `autoZero` | 开 | 开/关 | 仅当尚无最小行程时生效：目标稳定后把当前距离取为最小行程；本次上电内有效，点“保存并应用”或“立即归零”才写入 NVS；一旦已设置，不再自动覆盖 |
| 检测下限 `detectMinCm` | 3 cm | 0.5–20 cm | 太近的测量被忽略 |
| 最少有效分区 `minZones` | 2 | 1–8 | 越小越灵敏，也更容易被单区噪声触发 |
| 同簇深度差 `clusterMm` | 80 mm | 10–200 mm | 只有距离差在此以内的有效分区才合成同一目标 |
| 目标丢失判定 `lostMs` | 300 ms | 50–2000 ms | 无目标超过此时间才判定丢目标并保持 L0 |
| 首次自动取零稳定时间 `zeroStableMs` | 1000 ms | 200–5000 ms | 尚未设最小行程时，需要稳定多久才自动取零 |
| 首次自动取零抖动阈值 `zeroJitterMm` | 20 mm | 2–100 mm | 稳定判定允许的最大距离抖动 |
| 首次自动取零窗口下限 `zeroMinCm` | 4 cm | 1–50 cm | 低于此距离不自动取零 |
| 首次自动取零窗口上限 `zeroMaxCm` | 13 cm | 1–100 cm | 高于此距离不自动取零；会被检测上限夹住 |

约束：检测下限必须小于检测上限；首次自动取零窗口会被夹在检测范围内。
**检测范围要覆盖最小行程到最大行程**（`detectMaxCm >= minStrokeCm + strokeCm`），
否则超过检测上限的位置不会产生目标，L0 会保持上次数值。L0 公式：
`L0 = clamp( (distance - minStrokeCm) / strokeCm × 9999, 0, 9999 )`。
这些范围在固件里还会再 clamp 一次，网页显示的值以设备回报为准。

### ToF 侦测速率调试

- 分辨率在固件中固定为 **4×4（16 分区）**；网页只调测距频率 `tofHz`，范围 **1–60 Hz**，默认 30 Hz。
- 保存后主循环重启传感器的测距会话并应用新频率；`tofAppliedHz` 是雷达已应用的设定值。页面徽章同时显示 `tofMeasuredHz`（每秒窗口内数到的新帧数）作为实测参考。
- 4×4 的 60 Hz 档受传感器输出和 I2C/调度影响，实测约 **57–58 Hz**；15 Hz 档实测约 15 Hz，30 Hz 档约 29–30 Hz。这是传感器实际出帧率，不是 TCode 重发计数。
- 蓝牙通知和 USB 串口 TCode 跟随 ToF 新帧发送；WiFi UDP 打开时也按同一帧率发送（关闭时 `udpPackets` 不增长）。

### 无线 TCode 参数

| 参数 | 默认 | 说明 |
|---|---|---|
| WiFi UDP `udpEnabled` | 关 | 仅在设备作为 STA 连接路由器后工作。每帧 TCode 通过路由器 LAN 用 UDP 发出；本地绑定 8888、默认目标 `auto:8889`。STA 未连接或 **路由器 WiFi 已关闭**时即使勾选也不绑定/不发送；重新开启后自动恢复；与 USB 串口、BLE 输出不冲突 |
| UDP 目标地址 `udpHost` | `auto` | `auto` 自动使用 `WiFi.broadcastIP()`（STA 当前子网广播，例如 `192.168.5.255`）；也可填同路由器下接收电脑的 IPv4（如 `192.168.5.66`）。填损坏的地址会回退到 `auto`；广播若有重复可改 unicast |
| UDP 目标端口 `udpPort` | `8889` | 1–65535；BusDriver 的 Udp 输入端口就是这里。也可用 `tools/udp_probe.py` 先测试监听 |
| 蓝牙 BLE `bleEnabled` | 开 | 广播名 `LSR1`；打开时广播 Nordic UART Service（NUS），TX 通知携带和 USB 串口相同的 `L0xxxx\r\n`。关闭后停止广播/通知；控制蓝牙不配对 |

**动作说明**

- **立即归零**：等同板上 BOOT 短按。把当前**有效目标**的滤波距离设为新的最小行程（零位），L0=0；同时保存到 NVS。需要当前有有效目标，否则固件显示 `ZERO FAIL`、原零位不变。
- **最小行程（零点）滑块**：直接指定 L0=0 的距离值；拖动/保存后零位立即跟着平移，并写入 NVS。改总行程只改变 0→9999 的跨度，不移动零位。
- **暂停 / 继续**：等同 BOOT 长按。暂停期间 L0 固定输出 0（最小行程零位）。
- **恢复默认**：恢复除最小行程/零位以外的其它参数与无线开关默认值并保存到 NVS，**不改最小行程/零点，也不清除路由器 WiFi 凭据或“开启/关闭路由器 WiFi”状态**。默认 ToF 30 Hz、UDP 关闭、BLE 开启、UDP 目标 `auto:8889`、总行程 7.5 cm。

## 无线 TCode 输出

USB 串口一直按原有方式输出。WiFi UDP 与 BLE 是叠加在串口之外的无线输出，格式完全一样：`L0` + 4 位十进制 + CRLF。发送节奏跟随新的 ToF 帧（默认 30 Hz；网页可调到 1–60 Hz，实测会按新速率变化）。下面两种方式都是把数据送给 BusDriver 的 **Udp 8889** 输入；实际接同一个 BusDriver 时选其中一种即可。

### WiFi UDP（路由器模式）

1. 先在 Web Hub 的“路由器 WiFi”面板让 LSR1 连上 **2.4 GHz 路由器**（`staState=connected`）。电脑也接入同一路由器的 LAN（有线、2.4G 或 5G 的 WiFi 均可）。
2. 打开 Web Hub 的“无线 TCode 输出”区，勾选 **WiFi UDP TCode 输出**，目标保持 `auto`（自动用 STA 子网广播）或填电脑在路由器下的 IPv4，点“保存并应用”。
3. 在 BusDriver 里选 Values source = Udp、Port = 8889，点 Start Udp。

- 仅当设备作为 STA 连接路由器时发送。`staState` 不是 `connected` 时即使开关打开也 `udpBound=0`，不会在热点/旧 AP 子网发送；路由器连接恢复后自动重新绑定。UDP socket 本地绑定端口 8888，状态里的 `udpTarget` 显示本次实际使用的目标地址。
- `udpHost=auto` 是默认值：每次 STA 连上后按 `WiFi.broadcastIP()` 计算当前子网广播（如 `192.168.5.255`）。路由器的网段变了也会自动跟着变。
- 如收不到或怀疑重复：将 `udpHost` 改成接收电脑在同路由器下的 IP（`ipconfig` 中 WLAN 的 IPv4，例如实测的 `192.168.5.66`）再保存。实测 unicast 4.03 s 收到 118 帧（29.5 fps，无重复）；某些 Windows WiFi 驱动会为广播帧交付两次（内容相同的重复帧，对 BusDriver 通常无害）。
- Windows 上如收不到：检查 Windows 防火墙是否为 VaM / 接收程序放行 **UDP 8889**。接收测试可用 `python tools/udp_probe.py --host 0.0.0.0 --port 8889`（BusDriver 占用端口时先停 BusDriver）；页面显示“WiFi UDP 已发 N 包”只表示设备侧 `endPacket()` 成功，最终以接收端为准。
- 不能与旧的编译期 `TCODE_USE_UDP` 同时使用；本仓库默认只走 Web Hub 运行时 UDP（`WIRELESS_UDP_ENABLED_DEFAULT` 初始为 0）。

### 蓝牙 BLE + PC 桥接

ESP32-S3 的蓝牙是 **BLE**，不是经典蓝牙 SPP，所以 Windows 不会出现“蓝牙串口 COM”。LSR1 作为 BLE 外设，广播名 **`LSR1`**，提供 Nordic UART Service：

| 角色 | UUID | 属性 |
|---|---|---|
| Service | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | NUS |
| TX（设备 → 主机） | `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | Notify / Read |
| RX（保留） | `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | Write / Write without response |

TX 通知的内容与串口相同，例如 `L05000\r\n`。默认 BLE 输出是开的；Web Hub 里取消“蓝牙 BLE TCode 输出”会停止广播并停发，重新勾选即可恢复。没有配对码/绑定，附近任何 BLE 客户端都可订阅，适合个人临时使用。

**直接看数据**：手机 BLE 工具（nRF Connect、LightBlue 等）扫描 `LSR1` → 连接 → 找到 Service `6E400001-…` → 订阅 `6E400003-…` 的 notifications。

**给 BusDriver 用**（Windows/Linux/macOS，需 Python 3.10+ 和 BLE 适配器）：

```powershell
python -m pip install -r requirements.txt
python tools/ble_bridge.py
```

脚本会扫描并连接 `LSR1`，订阅 TX 通知，把每条 TCode 转发到本机 UDP `127.0.0.1:8889`；在 BusDriver 里选 Udp、端口 8889，点 Start Udp。选项见 `python tools/ble_bridge.py --help`；BLE 断开后自动重新扫描，Ctrl+C 结束。若 BusDriver 的 UDP 在别的地址，可用 `--udp-host` 指定。

**只查 WiFi UDP 收包**（BusDriver 未占端口时）：`python tools/udp_probe.py` 会在 8889 上监听并打印收到的 `L0xxxx`。

## 实测结果（2026-12-24 ~ 12-25）

- **最终（路由器 WiFi 开关 + STA + 扫描 + ToF 速率调试）编译**：`Sketch uses 1362739 bytes (43%)`，
  全局变量 55880 bytes (17%)，剩余 271800 bytes 本地内存；esptool 写应用区 0x10000
  后 `Hash of data verified`。
- **ToF 速率串口实测（4×4 固定）**：`tofHz=15` → 4 s 60 帧、中位 66.53 ms；
  `tofHz=60` → 4 s 230 帧、中位 17.39 ms（约 57.5 Hz）；回到默认 `30` → 4 s 117 帧、
  中位 34.28 ms（约 29.3 Hz）。状态 `tofAppliedHz` 依次为 15/60/30，`tofMeasuredHz`
  约 15.0/57.7/29.3 Hz；切换到新速率约 1 s 内恢复出帧，期间页面显示“正在切换…”。
- **路由器 STA 实测**：从 Web Hub 提交 2.4 GHz WPA2 凭据后 `staState=connected`，
  设备 DHCP 地址 `192.168.5.67`、RSSI -46~-52 dBm；电脑也在 `192.168.5.66/24` 后
  ping 和 `http://192.168.5.67/api/status` 均可达，`/` 仍为 `LSR1 · Web Hub`。
  经 DTR 复位后 `uptime=5` 时自动重连同一路由器/IP，`tof=30 Hz`、`udpBound=1`、
  `udpErrors=0`；WiFi 凭据、`tofHz`、`udpHost=auto`、最小行程设置都跨重启保留。
- **WiFi 扫描实测**：`GET /api/wifi/scan?start=1` 异步启动，随后轮询返回 37 个网络，
  包含 2.4 GHz 目标且没有 5 GHz SSID。实际点击网页“扫描附近 WiFi”后射频暂停约 9 s
  （AP 与 STA 都短暂离线），随后自动恢复，列表显示 36 个可用项，`Runtime.exceptionThrown`
  为空、没有横向溢出。扫描期间页面会提示重连 `LSR1-Hub` 并自动重试；结果由设备缓存
  （直到下一次扫描），断线恢复后仍能取回。
- **路由器 WiFi 开关实测**：在 Web Hub 点击“关闭路由器 WiFi”后 `staState=disabled`、
  `staEnabled=0`、`staIp=""`、`staRssi=0`，`udpBound=0`，`udpPackets` 在 3 s 内保持
  117→117；同时 ToF 仍为约 29 Hz、BLE 仍在广播、开放 `LSR1-Hub` 仍能打开页面。
  DTR 复位后仍 `staState=disabled, staEnabled=0, udpBound=0`（关闭状态持久化）。
  再点“开启路由器 WiFi”（或 `POST /api/wifi/power enabled=1`）：约 2 秒后
  `staState=connected, staIp=192.168.5.67, udpBound=1`（`udpTarget=192.168.5.255`），
  UDP 计数 2 s 内 6→66（约 30/秒）。实际网页按钮完成 开启→连接→关闭→再开启
  循环，按钮文字和 WiFi/UDP 徽章都同步，`Runtime.exceptionThrown` 为空。
- **最终设备状态**：`staEnabled=1`，已连接 2.4 GHz 路由器（设备 IP `192.168.5.67`），`udpEnabled=1,
  udpHost=auto, udpPort=8889`（`udpTarget=192.168.5.255`），`tofHz=30`, `minStrokeCm=4.0`,
  `zeroDist=40 mm`, `zero=1`, `armed=1`, `BLE 开启`。空载时 `udpPackets` 约 30/秒、
  `udpErrors=0`。参数、开关和凭据保存在 `lsr1cfg`；`restore defaults` 不改最小行程、
  路由器 WiFi 开关状态和已存 WiFi。
- **单极性 L0 实测**：临时提高检测上限后目标在 `fd≈348.5 mm`：
  - `minStrokeCm=30, strokeCm=7.5` → `zeroDist=300.0`, `L0=6263`
    （按同一帧 `(347-300)/75×9999` 约 6266，随距离自然抖动）；
  - 只把最小行程改成 `32 cm` → `zeroDist=320.0`, `L0=3468`（约 3466）；
  - `minStrokeCm=30, strokeCm=15` → `L0=3018`（约 3020）；
  - `minStrokeCm=40 > fd` → `L0=0`（在最小行程以下夹到 0）；
  - 全程 `zero=1`、`state=TRACKING`。改最小行程立即改变零位和 L0，不需要重启。
- **重启后持久化**：把 `minStrokeCm=40, strokeCm=15, detectMaxCm=100` 写入后
  经串口 DTR 复位；重启后 `uptime≈21`，`zero=1, zeroDist=400.0, l0=0`，且
  `strokeCm=15.00, minStrokeCm=40.00, detectMaxCm=100.00` 均保留。随后执行
  “恢复默认”：`minStrokeCm` 不被重置（仍为 40），其它回 7.5/13/0.35；最后
  手动把最小行程设回 `4.0 cm` 作为交付默认状态。重启后 `zero` 保持 1，证明
  零位现在作为可编辑参数持久保存在 `lsr1cfg`。
- **热点/页面**：`LSR1-Hub`（无密码开放热点）可扫描、可连接，网关
  192.168.4.1、本机获 192.168.4.2；`/` 的 `<title>` 为 `LSR1 · Web Hub`，
  `/api/status` 返回 200。页面含新的“ToF 侦测速率”“路由器 WiFi”和“无线 TCode 输出”区块并正常显示。
- **Web API 参数动作**：实测 EMA 0.35→0.42 经网页保存并回读成功；暂停/继续
  切换 armed；恢复默认后回到 0.35 / 7.5。390 px 手机宽度无横向溢出。
- **BLE 发送实测**：Windows `bleak 3.1.0` 扫描到 `LSR1`
  （BLE 地址 `DC:0A:69:D6:15:D9`），连接后看到 NUS service 与 TX
  characteristic；订阅 4 s 收到 120 条通知共 960 字节，内容全为
  `L05000\r\n`（当时传感器无目标）。通知间隔中位 30.09 ms、平均 34.16 ms。
- **BLE 开关**：`bleEnabled=0` 后 `bleAdvertising=0`，重新扫描不到 `LSR1`；
  `bleEnabled=1` 后 `bleAdvertising=1`，重新扫描又能找到。
- **BLE 桥接实测**：`tools/ble_bridge.py` 连接并转发 534 帧到本机
  `127.0.0.1:18889`，同时 `tools/udp_probe.py` 收到 534 帧，端到端成功。
- **WiFi UDP 路由器端到端**：STA 连接后设 `udpEnabled=1, udpHost=auto`，
  `udpTarget=192.168.5.255`、`udpBound=1`、`udpErrors=0`；30 Hz 档 `udpPackets`
  约 30/秒，连续 3 s 增加 90。最终固件用 `tools/udp_probe.py --seconds 5` 收到来自
  `192.168.5.67:8888` 的 276 帧 `L00000\r\n`（广播在 Windows 上被重复交付同值帧，
  所以份数约为发送数的两倍）；目标改为电脑 IP `192.168.5.66` 时 4.03 s 收到
  118 帧（29.5 fps）。要求无重复时用电脑具体 IP。
- **未在 VaM 内启动 BusDriver 的 Udp 源做最终验收**；但 PC 上真实的 UDP 接收 socket
  已在路由器 LAN 上收到设备帧，且内容为 `L0xxxx\r\n`。如 BusDriver 收不到，先检查
  Windows 防火墙 UDP 8889 和页面显示的实际 `udpTarget`/`udpPort`。
- **UDP 计数注意**：`udpErrors` 累计的是 `endPacket()` 失败次数。接收端没监听、
  unicast 收到 ICMP 拒绝，或扫描导致 WiFi 短暂切换时可能增加；最终重启后
  `udpHost=auto`、30 Hz 档空载实测 `udpBound=1` 且 `udpErrors=0`。
- **首次自动取零**：仅在还没有最小行程时(`zero=0`)使用；首次稳定后取当前
  距离为最小行程，但**不直接写 NVS**（需点“保存并应用”或“立即归零”/BOOT
  才持久化），避免启动瞬间写 Flash 引起电源波动；一旦已有最小行程(重启后加载
  `zeroSet=true`)不会自动覆盖。固定零位请用“立即归零”或直接调最小行程滑块。
- **零点/最小行程现在是持久参数**：掉电后保留；改它会立即移动零位。无目标时
  L0 按旧逻辑保持上次数值（不是自动回零），请按“立即归零”或在页面设置最小
  行程到实际零位。`restore defaults` 不改最小行程/零点。
- 以上测试没有改接线、传感器或 BusDriver 串口方式。

## 固件文件与烧录

`../firmware/prebuilt/` 里有两个文件，任选一种：

| 文件 | 用法 |
|---|---|
| `LSR1_webhub_v1_merged.bin` | **完整镜像，写到 0x00000000**（含 bootloader、分区、boot_app0、app）。等同于从 0x0 重新刷写，NVS 里的网页参数会回到默认值 |
| `LSR1_webhub_v1_app.bin` | 应用区，**写到 0x10000**。保留 bootloader/分区；本版 NVS namespace 为 `lsr1cfg`，若此前没有同名配置则从默认参数开始 |

在仓库根目录使用 `esptool`（端口按实际 COM 口修改）：

```powershell
# 完整镜像，0x0
esptool --chip esp32s3 --port COM3 --baud 921600 `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x0 firmware/prebuilt/LSR1_webhub_v1_merged.bin

# 或只更新应用区，0x10000（保留现有 NVS 内容）
esptool --chip esp32s3 --port COM3 --baud 921600 `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 firmware/prebuilt/LSR1_webhub_v1_app.bin
```

编译参数（Arduino ESP32 core 3.3.12）：

```
FQBN: esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB
```

## 源码 / 想改热点名或密码

[firmware/LSR1/](../firmware/LSR1/) 是完整可编译的 Arduino sketch：

- `config.h`：第 8 节 `WEB_HUB` 开关、`WEB_HUB_SSID="LSR1-Hub"`、
  `WEB_HUB_PASS=""`（空字符串 = 开放无密码；填至少 8 位密码则启用 WPA2）、`WIFI_STA_CONNECT_TIMEOUT_MS`、
  `WIFI_STA_RETRY_MS`、`WIFI_STA_HOSTNAME`；第 9 节是无线输出默认值：
  `WIRELESS_UDP_ENABLED_DEFAULT`（默认 0）、`WIRELESS_UDP_HOST_DEFAULT` (`auto`)、
  `WIRELESS_UDP_PORT_DEFAULT` (8889)、`BLE_TCODE_ENABLED_DEFAULT`（默认 1）、
  `BLE_DEVICE_NAME` (`LSR1`)。路由器 SSID/密码没有编译进源码，由 Web Hub 写入 NVS。
- `LSR1.ino`：
  - 运行时变量 `gStrokeMm / zeroDist / gDistMinMm / gDistMaxMm / gEma / …`，
    初始值来自 `config.h`，启动时由 NVS 覆盖；`gStrokeMm` 是 0..9999 的完整跨度。
  - 屏幕顶部产品名称显示 **`LSR1`**；页脚动态显示 `ToF 4x4 <tofHz>Hz`，以及
    `AP 192.168.4.1 STA <路由器IP>`（未连接时显示 `Web hub AP 192.168.4.1`）。
  - `setup()` 在 Wire 初始化后调用 `webHubBegin()` 和 `bleLinkBegin()`；
    显示屏任务（core 0）里执行 `webHubLoop()`，不占用主循环的 30 Hz TCode 节奏。
  - `loop()` 处理网页来的 `zero` / `toggle` / ToF 速率变更请求（标志位，下一次主循环执行）。
  - `gTofRangingHz` 为设定速率、`gTofAppliedHz` 为已应用值、`gTofMeasuredHz` 为实测值；
    `applyTofRangingRate()` 在安全的主循环里 stop→set→start 测距，不会从 Web 任务并发操作 I2C。
    `readTofFrame()` 仅读取固定 4×4 的 16 个分区；分辨率暂不在网页可调。
  - `sendTCode()` 在 USB 串口输出之外，按开关发送 WiFi UDP 与 BLE 通知（同一份
    `L0xxxx\r\n`）；`wifiUdpRuntimeTick()` 管理 UDP 绑定，`bleLinkLoop()`
    管理 BLE 广播重启/关闭。
- `ble_link.h`：BLE NUS 服务、TX/RX characteristic、广告与连接回调；
  ESP32-S3 BLE-only 实现，没有经典蓝牙 SPP。
- `web_hub.h`：ESP32 `WebServer` 路由、JSON 状态、表单参数、动作处理、
  新无线参数校验、路由器 STA 状态机（`gStaEnabled` / `HUB_STA_DISABLED`）、非阻塞扫描 `/api/wifi/scan`、连接/忘记/开关接口（`/api/wifi/power`）、
  `Preferences` 读写（NVS namespace `lsr1cfg`）。WiFi 模式为 `WIFI_AP_STA`：
  AP 永远是配置备用，STA 连接成功后 WiFi UDP 才绑定并发送。
- `web_ui.html`：可编辑的网页源文件（HTML/CSS/JS 全内联，无外网依赖）。
- `web_ui_html.h`：由 `../firmware/tools/gen_web_header.py` 从 `web_ui.html` 生成、
  嵌入 PROGMEM 的头文件。改完 HTML 后运行它会重新生成。
- `distance_tracker.h/.cpp`、`LSR1.ino` 的内部 C++ namespace 同步为 `lsr1`。
- `tools/ble_bridge.py`：PC 端 BLE NUS → UDP 桥（依赖 `bleak`）；
  `tools/udp_probe.py`：仅用标准库的 UDP 监听诊断脚本；`requirements.txt`
  列出 Python 依赖。

设置持久化：普通参数修改后点击“保存并应用”才写入 NVS；只拖滑块不点按钮不会保存。
“路由器 WiFi”的保存并连接/忘记/关闭或开启模式会立即写 NVS（开关为 `staOn`）；手动“立即归零”和 BOOT 短按会保存新的
最小行程，首次自动取零只在本次上电内生效（点保存/立即归零后持久化）。
将 `config.h` 中 `WEB_HUB` 设为 0 可以编译回不带 WiFi 的版本（本次未做回归烧录）。

## 接口（方便以后接自己的脚本/插件）

```http
GET  /                       → HTML 控制页
GET  /api/status             → 实时 JSON（见下）
POST /api/config             → application/x-www-form-urlencoded；只传要改的字段即可
POST /api/action?do=zero     → 请求立即归零（等同 BOOT 短按）
POST /api/action?do=toggle   → 请求暂停 / 继续（等同 BOOT 长按）
POST /api/action?do=defaults → 参数恢复默认并写 NVS
GET  /api/wifi/scan?start=1  → 启动异步扫描（2.4 GHz）；立即返回 scanning 状态
GET  /api/wifi/scan          → 轮询扫描；完成后返回缓存 networks 列表
POST /api/wifi/connect       → form ssid=…&password=…；保存 NVS 并连接路由器
POST /api/wifi/forget        → 清除已保存的路由器凭据（配置热点保留）
POST /api/wifi/power         → form enabled=1|0：开启/关闭路由器 WiFi 模式（无参数则切换）
```

`/api/config` 的字段就是上表里的英文键：`minStrokeCm, strokeCm, detectMaxCm, ema,
autoZero, tofHz, detectMinCm, minZones, clusterMm, lostMs, zeroStableMs, zeroJitterMm,
zeroMinCm, zeroMaxCm, udpEnabled, udpHost, udpPort, bleEnabled`。
布尔/开关用 1/0。只传部分字段时，其余字段保持不变；
`udpHost` 可为 `auto` 或合法 IPv4；损坏的地址会回退到 `auto`。扫描接口 `networks[]`
的每项为 `{ssid, rssi, ch, enc}`（`enc=0` 为开放网络）。`/api/wifi/connect` 的
SSID 最长 32 字符、密码最长 64 字符；密码只写不回显，不包含在 `/api/status` 中。

`/api/status` 示例（实际字段结构）：

```json
{"ok":1,"uptime":98,"tof":1,"target":0,"zero":1,"armed":1,
 "distance":0.0,"raw":0.0,"zeroDist":40.0,"zones":0,"l0":0,
 "state":"OUT_OF_RANGE","targetAgeMs":0,"clients":0,
 "tofMeasuredHz":29.3,"tofAppliedHz":30,
 "staState":"connected","staEnabled":1,"staConfigured":1,"staSsid":"YourRouter-2.4G",
 "staIp":"192.168.5.67","staRssi":-52,
 "udpBound":1,"udpPackets":2748,"udpErrors":0,"udpTarget":"192.168.5.255",
 "bleConnected":0,"bleNotifications":0,"bleAdvertising":1,
 "cfg":{"strokeCm":7.50,"minStrokeCm":4.00,"detectMinCm":3.00,"detectMaxCm":13.00,
        "ema":0.35,"minZones":2,"clusterMm":80.0,"lostMs":300,
        "autoZero":1,"zeroStableMs":1000,"zeroJitterMm":20.0,
        "zeroMinCm":4.00,"zeroMaxCm":13.00,
        "udpEnabled":1,"udpHost":"auto","udpPort":8889,"bleEnabled":1,"tofHz":30}}
```

字段：`distance`=EMA 滤波距离(mm)，`raw`=原始 cluster 距离(mm)，
`zeroDist`=最小行程距离/零位(mm)，`l0`=最近一次 TCode 输出值（0=最小行程、9999=最小行程+总行程），`zones`=当前有效分区数，
`state`=状态字符串，`targetAgeMs`=距离上次有效目标的时间，`clients`=`LSR1-Hub`
热点上的客户端数（不包含通过路由器 STA 访问的客户端），`uptime`=秒。
路由器/ToF 字段：`staState`=`unconfigured/connecting/connected/failed/disabled`；
`staEnabled`=路由器 WiFi 模式开关（1 开/0 关；关闭时 `staState=disabled`、`staIp=""`、
`udpBound=0`，但保留 `staSsid` 和密码，重新开启自动重连）；
`staSsid`=保存的目标 SSID（不回显密码）；`staIp`=STA 获得的 IPv4（未连接为空）；
`staRssi`=STA 信号 dBm；`tofAppliedHz`=已应用的测距频率，`cfg.tofHz`=设定值，
`tofMeasuredHz`=每秒窗口的实测 ToF 新帧率；固定 `4×4`、16 分区。
无线字段：`udpBound`=UDP socket 已绑定；`udpPackets`/`udpErrors`=累计成功
`endPacket()` 数/错误数（复位后从 0 计，不随开关清零）；`udpTarget`=当前解析出的
实际目标 IP（`udpHost=auto` 时为 STA 子网广播）；`bleConnected`=有
BLE 客户端连接；`bleNotifications`=累计 notify() 调用次数；`bleAdvertising`=
正在广播。`cfg.udpEnabled`、`cfg.udpHost`、`cfg.udpPort`、`cfg.bleEnabled`、
`cfg.tofHz` 是当前配置。

## 注意 / 限制

- **只支持 2.4 GHz WiFi**：ESP32-S3 不能扫描或连接 5 GHz SSID；双频路由器请选 2.4G 那个名称。
- 配置热点名和 IP 固定为 `LSR1-Hub` / `192.168.4.1`，路由器模式 IP 由 DHCP 分配并显示在页首/屏幕；没有 mDNS、HTTPS 或云端中转。STA 模式下路由器 LAN 的设备可用 `http://<设备IP>/` 访问，手机也可以用 AP 地址配置。
- 配置热点 `LSR1-Hub` 当前是**开放 AP（无密码）**，同一热点或路由器 LAN 内能访问页面的人都能改参数；请仅在可信环境使用。要加锁可在 `config.h` 设置至少 8 位的 `WEB_HUB_PASS`。路由器密码保存在 ESP32 NVS `lsr1cfg`（不编译进源码、不会在 `/api/status` 回显），请保管好设备。
- WiFi UDP 只在设备作为 STA 连上路由器后存在，完全走路由器的局域网；设备不会转发互联网，也不依赖外网连通，路由器无外网仍可用。STA 断开时 `udpBound=0`，恢复后自动重新绑定。
- 点 **关闭路由器 WiFi** 会断开 STA、停止自动重试并让 WiFi UDP 自动暂停（`udpEnabled` 设置本身不变，重新开启后会恢复发送）。WiFi 密码和配置热点保留，开关状态 `staOn` 写 NVS，重启后仍生效；`/api/wifi/connect` 或再次开启会把模式重新打开。
- 网页扫描会短暂占用 WiFi 射频并让 AP/STA 断线约 10 秒；等系统恢复或重连 `LSR1-Hub` 后页面会自动刷新结果；扫描结果缓存到下一次扫描/重启。
- 蓝牙是 BLE-only：需要 PC 桥接才能作为 BusDriver 的 Udp 输入，不能像经典蓝牙 SPP 那样直接枚举成 COM 口。BLE 不配对、不加密，附近客户端可订阅；不要把这当成安全通道。
- 无线方式只改传输，不改 TCode 内容。USB 串口、WiFi UDP、BLE 可独立开关；同一个 BusDriver 的 Udp 8889 不要同时接 WiFi 与 BLE 两路，以免收到重复帧。
- 传感器在 Z=28 mm 装好后，网页显示的“距离”就是 TCode/L0 使用的那个
  `fd`，不是卷尺读数；原始值在数字下方。
- 网页暂停只改变 TCode L0 输出（暂停期间固定 0，即最小行程零位），不会断开 BusDriver 或串口。
- 修改参数后屏幕的 `ToF` 颜色刻度也会跟着检测上下限变化。
