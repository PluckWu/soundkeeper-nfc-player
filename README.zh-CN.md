<div align="center">
  <h1>
    <img src="assets/images/logo.svg" alt="SoundKeeper Logo" width="52" height="52" align="absmiddle" />
    &nbsp;记忆刻录 · SoundKeeper
  </h1>

  <p>
    <a href="https://github.com/PluckWu/soundkeeper-nfc-player/stargazers"><img src="https://img.shields.io/github/stars/PluckWu/soundkeeper-nfc-player?style=flat&color=E25B2D" alt="GitHub Stars" /></a>
    <img src="https://img.shields.io/badge/硬件主控-ESP32-1E293B?style=flat&logo=espressif&logoColor=white" alt="ESP32" />
    <img src="https://img.shields.io/badge/射频-MFRC522%20NFC-0EA5E9?style=flat" alt="NFC MFRC522" />
    <img src="https://img.shields.io/badge/音频-I2S%20%2B%20经典蓝牙%20A2DP-10B981?style=flat" alt="I2S + 蓝牙 A2DP" />
    <img src="https://img.shields.io/badge/交互-手机%20Web%20控制页-F59E0B?style=flat" alt="手机 Web 控制页" />
  </p>

  <p>
    <a href="README.md">English</a> &nbsp;·&nbsp; <strong>简体中文</strong>
  </p>

  <h3>放上一张迷你黑胶，让音乐自然响起。</h3>

  <p>
    “人永远无法判断一个瞬间的价值，直到这个瞬间变成回忆。”<br />
    一台基于 ESP32 的复古迷你黑胶 NFC 音乐盒，将实体小唱片与离线 MP3 播放、<br />
    经典蓝牙音箱、局域网搜歌点播及灵感自动选曲融为一体。
  </p>

  <p>
    <a href="#核心功能与六唱片交互">核心功能</a> &nbsp;·&nbsp;
    <a href="#系统架构">系统架构</a> &nbsp;·&nbsp;
    <a href="#硬件概览">硬件概览</a> &nbsp;·&nbsp;
    <a href="#快速开始">快速开始</a> &nbsp;·&nbsp;
    <a href="#目录结构">目录结构</a> &nbsp;·&nbsp;
    <a href="#详细文档">详细文档</a>
  </p>
</div>

<br />

<p align="center">
  <img src="assets/images/hero_closed.jpg" alt="SoundKeeper 整机实拍" width="46%" />
  &nbsp;&nbsp;
  <img src="assets/images/nfc_records.jpg" alt="六张 NFC 迷你黑胶唱片" width="46%" />
</p>

---

## 核心功能与六唱片交互

SoundKeeper 将**六张内嵌 13.56 MHz NFC 标签（`NTAG213`）的迷你黑胶唱片**映射为不同交互入口，所有声音统一经由 `ESP32` + `MAX98357A` I²S 数字功放与内置扬声器输出：

| 唱片 | 模式 | 交互行为 |
| :---: | :--- | :--- |
| **A / B / C** | **本地 MP3 播放** | 刷入后立即从 microSD 卡淡入播放对应曲目；拿走唱片音乐继续播放，直接换卡立即切换，离开满 1 秒后再次刷入从头重播。 |
| **D** | **经典蓝牙音箱** | 自动切换为 A2DP Sink 蓝牙音箱（`SoundKeeper-xxxx`），连接成功时发出清脆双音提示。进入蓝牙时动态释放 Wi-Fi 内存，保障无 PSRAM 的 ESP32 稳定运行。 |
| **E** | **局域网搜歌点播** | 手机或电脑控制页（`http://192.168.4.1` 或 `http://soundkeeper.local`）在前台接管时，刷入即弹出搜索框，支持检索电脑曲库（电脑未开启时自动回退至 SD 卡内置 6 首演示曲目）。 |
| **F** | **灵感一句话选曲** | 刷入后弹出「输入灵感」文本框（例如 *“雨后的校园”*），根据情绪与场景关键词自动匹配并播放最契合的一首歌。 |

### 实体操控与状态反馈
- **单颗播放/暂停按键（`GPIO 27`）**：短按暂停或从原进度继续；曲终停止不自动循环，此时短按从头重播。
- **音量调节电位器（`GPIO 34`）**：`B10K` 线性电位器配合 ADC 滤波与非线性映射曲线，低音量区调节细腻顺滑。
- **RGB 状态指示灯（`GPIO 16 / 17 / 21`）**：暖白常亮（待机 / 曲终）、绿灯（播放中）、黄灯（已暂停）、蓝灯（蓝牙模式）、红灯短闪两次（未知卡 / 文件缺失）、红灯周期闪烁（硬件故障）。
- **供电系统**：`5V 2A` UPS 充放电模块 + 实体拨杆总开关，支持电池独立供电与 USB-C 边充边用无缝切换。

<p align="center">
  <img src="assets/images/internal_wiring.jpg" alt="内部装配与走线" width="54%" />
  &nbsp;&nbsp;
  <img src="assets/images/web_ui_mobile.jpg" alt="手机端 Web 控制界面" width="32%" />
</p>

---

## 系统架构

```mermaid
flowchart LR
    Phone["手机 / 电脑浏览器"] <-->|"Wi-Fi HTTP / mDNS"| ESP32["ESP32 固件"]
    PC["电脑曲库服务（可选）"] <-->|"局域网 HTTP :8765 / USB"| ESP32
    NFC["MFRC522 + NFC 唱片"] -->|"SPI (VSPI)"| ESP32
    SD["microSD 卡（MP3 + mappings.json）"] <-->|"SPI (VSPI)"| ESP32
    BT["手机蓝牙音频（A2DP Sink）"] -->|"经典蓝牙"| ESP32
    ESP32 -->|"I2S (44.1 kHz)"| AMP["MAX98357A + 双 8Ω 3W 扬声器"]
```

---

## 硬件概览

包含自定义排针载板 PCB（`hardware/pcb/`）与 3D 打印复古唱片机外壳（`hardware/enclosure/`）。完整 BOM 与工程约束见 [docs/hardware_handoff.md](docs/hardware_handoff.md)。

| 外设 | 模块 / 器件 | ESP32 GPIO | 说明 |
| :--- | :--- | :--- | :--- |
| 共用 SPI 总线 | `MFRC522` + `microSD` | `SCK 18` / `MISO 19` / `MOSI 23` | 主循环串行访问，避免总线冲突 |
| NFC 片选 / 复位 | `MFRC522` | `CS 5` / `RST 4` | CS 端接外部 10 kΩ 上拉 |
| microSD 片选 | `microSD` 模块 | `CS 32` | CS 端接外部 10 kΩ 上拉 |
| I²S 音频功放 | `MAX98357A` | `BCLK 26` / `LRC 25` / `DOUT 22` | 默认 9 dB 增益，单声道混合输出 |
| 播放 / 暂停键 | 自复位轻触开关 | `GPIO 27` | 低电平有效，`INPUT_PULLUP` |
| 音量旋钮 | `B10K` 电位器 | `GPIO 34` | `ADC1_CH6` + 0.1 µF 硬件滤波 |
| RGB 状态灯 | 直插 RGB LED | `R 16` / `G 17` / `B 21` | 串联 220 Ω 限流电阻，LEDC PWM |
| 电源模块 | `5V 2A` UPS + 拨杆开关 | `VIN 5V` / `GND` | USB-C 边充边用与无缝切换 |

<p align="center">
  <img src="hardware/pcb/pcb_layout.png" alt="PCB 布局图" width="46%" />
  &nbsp;&nbsp;
  <img src="hardware/enclosure/views/cad_shell.png" alt="外壳 CAD 视图" width="46%" />
</p>

---

## 快速开始

### 1. 生成设备本地密钥
固件编译依赖 `SoundKeeper/keys.h`（已被 `.gitignore` 忽略，避免凭据泄露）。运行脚本自动生成随机密码与曲库密钥：

```bash
python tools/keys.py
```

也可以手动复制模板并修改：

```bash
cp SoundKeeper/keys.h.example SoundKeeper/keys.h
```

### 2. 编译并烧录固件（`SoundKeeper/SoundKeeper.ino`）
- **开发环境**：Arduino ESP32 Core `3.3.x`
- **开发板配置**：`ESP32 Dev Module`、`4MB` Flash、`Huge APP` 分区、`DIO`
- **依赖库**：`MFRC522`、`ESP8266Audio`
- **两种运行模式**（通过编译宏 `STANDALONE_MODE` 控制）：
  - `STANDALONE_MODE=0`（默认）：**三端全无线模式** —— 连入手机 2.4 GHz 热点与电脑曲库协同工作；电脑未开时自动兜底读取 SD 卡内置 6 首演示曲目。
  - `STANDALONE_MODE=1`：**双端纯脱机模式** —— 仅由音乐盒自建热点 `SoundKeeper-8684`，手机直连即可完整体验，无需电脑。

若本机已有 `build-probe/` 编译缓存，也可使用增量编译脚本：

```bash
python tools/quick.py SoundKeeper                # 三端全无线模式
python tools/quick.py SoundKeeper --standalone   # 双端纯脱机模式
```

### 3. 重新打包嵌入式 Web 前端（可选）
前端源码位于 `web/`（`original.html`、`body.html`、`client.js`）。修改后可压缩重新生成 `SoundKeeper/page.h`：

```bash
python tools/page.py
```

### 4. 运行可选电脑端配套服务
安装 Python 依赖：

```bash
pip install -r requirements.txt
```

- **局域网电脑曲库服务**（监听 `8765` 端口，支持将任意 `歌手 - 歌名.mp3` 拖入 `catalog/` 自动扫描上线）：
  ```bash
  python tools/music.py
  # Windows 下可直接双击 启动电脑曲库.cmd
  ```
- **USB 伴侣转发服务**（在 D 蓝牙模式占用 Wi-Fi 内存期间，仍可通过 USB 维持手机端 E / F 点歌控制）：
  ```bash
  python tools/companion.py
  # Windows 下可直接双击 启动手机点歌_USB.cmd
  ```

### 5. 运行本地单元测试

```bash
python tools/test_music.py
python tools/test_link.py
```

---

## 目录结构

```text
.
├── SoundKeeper/          # ESP32 主固件（ino + 模块化头文件 + keys.h.example）
├── probe/                # 硬件引脚与外设自检固件
├── seed/                 # 一次性 SD 卡初始化与烧录工具
├── web/                  # 响应式手机 / 电脑 Web 控制页源码
├── catalog/              # 内置 6 首原创演示器乐曲目与 songs.json
├── tools/                # 增量编译、前端打包、电脑曲库、USB 转发与测试脚本
├── hardware/
│   ├── pcb/              # 原理图 PDF/PNG、PCB 布局图与 EDA 工程文件
│   └── enclosure/
│       ├── cad/          # STEP 装配体/零件与 SolidWorks 源文件
│       ├── stl/          # 可直接 3D 打印的 STL / 3MF 模型
│       └── views/        # 三视图与 CAD 预览图
├── assets/images/        # SVG Logo、整机实拍与界面展示图
├── docs/                 # 功能规格、硬件交接、架构路线与使用指南
├── 启动电脑曲库.cmd       # Windows 局域网曲库服务快捷启动脚本
├── 启动手机点歌_USB.cmd   # Windows USB 伴侣服务快捷启动脚本
└── requirements.txt      # Python 依赖清单
```

---

## 详细文档

| 文档 | 内容说明 |
| :--- | :--- |
| [docs/hardware_handoff.md](docs/hardware_handoff.md) | 硬件 BOM、锁定 GPIO 引脚映射与嵌入式开发约束 |
| [docs/user_guide.md](docs/user_guide.md) | 首次配置、无线配网、SD 卡维护与编译烧录说明 |
| [docs/demo_guide.md](docs/demo_guide.md) | 六张 NFC 唱片完整功能体验流程与排查速查 |
| [docs/spec_v2.md](docs/spec_v2.md) | V2.0 功能规格说明与 15 项快速验收清单 |
| [docs/architecture_v2.md](docs/architecture_v2.md) | V2.0 联网架构设计、接口规范与演进路线 |
| [docs/prd_v1.md](docs/prd_v1.md) | V1.0 离线版产品需求规格书 |
