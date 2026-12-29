# NFC 音乐盒 v2.0 —— 软硬件交接与固件开发文档

> 本文档记录 SoundKeeper V2.0 的硬件 BOM、锁定 GPIO 引脚映射与嵌入式固件开发约束。

---

## 1. 硬件清单与规格 (Hardware BOM)

| 位号 | 模块/器件名称 | 严格型号/规格 | 供电电压 | 通信/控制接口 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `U1`, `U2` | 主控开发板 | **ESP32 DevKit (30-Pin)** | 5V (`VIN`) | - | 板载 LDO 输出 `3V3` 给外设供电 |
| `H2` | NFC 读卡模块 | **MFRC522** | 3.3V | SPI (与 SD 卡共用总线) | `NSS` 已接 10kΩ 硬件上拉电阻 |
| `H4` | 存储卡模块 | **microSD 卡槽模块** | 3.3V | SPI (与 NFC 共用总线) | `CS` 已接 10kΩ 硬件上拉电阻 |
| `H5` | I2S 数字功放 | **MAX98357A** | 5V (`Vin`) | I2S | `SD` 与 `GAIN` 均悬空（默认 9dB 增益，单声道混合输出） |
| - | 扬声器 | **双 8Ω 3W 扬声器并联** | - | 接 MAX98357A 输出 | 等效阻抗 4Ω，最大输出功率约 3.2W |
| `H3` | 音量调节电位器 | **B10K 线性电位器** | 3.3V | ADC (模拟输入) | 输出端并联 `C2` (0.1µF) 硬件滤波电容 |
| `U10` | 播放/暂停按键 | **自复位轻触开关** | - | GPIO (数字输入) | 一端接 GPIO，一端接 `GND`（无外部上拉） |
| `U3` | 状态指示灯 | **直插 RGB LED (共阴极)** | 3.3V IO 驱动 | GPIO / PWM | R/G/B 均串联 **220Ω** 限流电阻，公共端接 `GND` |
| `U4`, `U5` | 电源系统 | **5V 2A UPS 模块 + 拨杆总开关** | 5V 输出 | 硬件物理控制 | 支持 Type-C 边充边用与无缝切换；ESP32 与功放 5V 端均配有 `100µF + 0.1µF` 去耦电容 |

---

## 2. 严格引脚映射表 (Pinout Mapping)

**⚠️ 严禁擅自更改以下引脚定义，所有代码必须严格以此表为准：**

### 2.1 共用 SPI 总线 (VSPI) —— MFRC522 & microSD
| 信号名称 | ESP32 丝印 | GPIO 编号 | 连接外设引脚 | 硬件电路说明 |
| :--- | :--- | :--- | :--- | :--- |
| **SPI_SCK** | `D18` | `GPIO 18` | `H2(MFRC522).SCK` & `H4(microSD).CLK` | 共用时钟线 |
| **SPI_MISO** | `D19` | `GPIO 19` | `H2(MFRC522).MISO` & `H4(microSD).MISO` | 共用主入从出 |
| **SPI_MOSI** | `D23` | `GPIO 23` | `H2(MFRC522).MOSI` & `H4(microSD).MOSI` | 共用主出从入 |
| **NFC_CS** | `D5` | `GPIO 5` | `H2(MFRC522).NSS` | 外部 10kΩ 上拉至 3.3V |
| **NFC_RST** | `D4` | `GPIO 4` | `H2(MFRC522).RST` | NFC 硬件复位脚 |
| **SD_CS** | `D32` | `GPIO 32` | `H4(microSD).CS` | 外部 10kΩ 上拉至 3.3V |

### 2.2 I2S 音频输出 —— MAX98357A
| 信号名称 | ESP32 丝印 | GPIO 编号 | 连接外设引脚 | 硬件电路说明 |
| :--- | :--- | :--- | :--- | :--- |
| **I2S_BCLK** | `D26` | `GPIO 26` | `H5(MAX98357A).BCLK` | 位时钟 |
| **I2S_LRC** | `D25` | `GPIO 25` | `H5(MAX98357A).LRC` | 左右声道时钟 (WS) |
| **I2S_DOUT** | `D22` | `GPIO 22` | `H5(MAX98357A).DIN` | 音频数据输出 |

### 2.3 人机交互外设 —— 按键、电位器、RGB LED
| 信号名称 | ESP32 丝印 | GPIO 编号 | 连接外设引脚 | 硬件电路说明 |
| :--- | :--- | :--- | :--- | :--- |
| **BTN_PLAY_PAUSE** | `D27` | `GPIO 27` | `U10(Play/Pause).A` | 低电平有效，**必须开启内部上拉 (`INPUT_PULLUP`)** |
| **POT_VOL_ADC** | `D34` | `GPIO 34` | `H3(B10k电位器).ADC` | ADC1_CH6 (仅输入引脚)，已接 0.1µF 滤波电容 |
| **LED_R** | `RX2` | `GPIO 16` | `U3(RGB).R` | 串联 220Ω 电阻，**高电平点亮** |
| **LED_G** | `TX2` | `GPIO 17` | `U3(RGB).G` | 串联 220Ω 电阻，**高电平点亮** |
| **LED_B** | `D21` | `GPIO 21` | `U3(RGB).B` | 串联 220Ω 电阻，**高电平点亮** |

### 2.4 推荐的 C/C++ 引脚宏定义 (`pins.h`)
```cpp
#pragma once

// Shared SPI Bus (VSPI)
#define PIN_SPI_SCK      18
#define PIN_SPI_MISO     19
#define PIN_SPI_MOSI     23

// MFRC522 NFC
#define PIN_NFC_CS       5
#define PIN_NFC_RST      4

// microSD Card
#define PIN_SD_CS        32

// MAX98357A I2S Audio
#define PIN_I2S_BCLK     26
#define PIN_I2S_LRC      25
#define PIN_I2S_DOUT     22

// User Interface
#define PIN_BTN_PLAY     27  // Active LOW, use INPUT_PULLUP
#define PIN_POT_VOL      34  // ADC1_CH6, input only
#define PIN_LED_R        16  // RX2, Active HIGH (Common Cathode)
#define PIN_LED_G        17  // TX2, Active HIGH (Common Cathode)
#define PIN_LED_B        21  // Active HIGH (Common Cathode)
```

---

## 3. 硬件约束与软件避坑指南 (Critical Constraints)

1. **SPI 总线共用冲突处理（最高优先级）**：
   * `MFRC522` 与 `microSD` 共用同一组 SPI 总线（`18/19/23`）。
   * **初始化顺序**：在 `setup()` 最开始，必须先将 `PIN_NFC_CS (5)` 和 `PIN_SD_CS (32)` 同时设为 `OUTPUT` 并拉高 (`HIGH`)，再依次初始化 `SPI.begin()`、`SD.begin()` 和 `mfrc522.PCD_Init()`。
   * **并发保护**：音频播放时会高频读取 SD 卡。严禁在未加锁的情况下同时轮询 NFC 和读取 SD 卡。如果使用 FreeRTOS 多任务，必须使用 `SemaphoreHandle_t` (Mutex) 保护 SPI 总线；或在单主循环中控制 NFC 轮询频率（例如每 200ms~300ms 轮询一次），确保不阻塞音频缓冲区填充导致声音卡顿。
2. **串口引脚复用注意**：
   * `GPIO 16 (RX2)` 和 `GPIO 17 (TX2)` 已被用于驱动 RGB LED 的红绿通道，**切勿在代码中初始化 `Serial2`**。调试日志统一使用默认的 `Serial` (`TX0`/`RX0`, 115200 bps)。
3. **按键消抖与上拉**：
   * `GPIO 27` 无外部上拉电阻，必须配置为 `INPUT_PULLUP`。按下时为 `LOW`，需实现软件消抖（建议 30ms~50ms）。
4. **电位器 ADC 滤波**：
   * `GPIO 34` 属于 ADC1，即使未来开启 Wi-Fi 也不受影响。ESP32 的 ADC 存在非线性与微小抖动，读取 12 位值（0~4095）后，建议做**滑动平均滤波 + 死区判断（Deadband）**，仅当变化量超过阈值时才更新音频库音量，避免频繁调用音量接口引起爆音。
5. **RGB LED 驱动逻辑**：
   * 原理图确认 `U3` 为**共阴极**，输出 `HIGH`（或 PWM 占空比 > 0）点亮。建议使用 ESP32 的 `LEDC` PWM 驱动以实现柔和亮度或呼吸灯效。

---

## 4. Demo 核心功能需求 (MVP)

1. **NFC 刷卡切歌**：
   * 读取放置的 NFC 卡片 UID。
   * 根据 UID 映射到 microSD 卡根目录下的对应音频文件（支持 `.mp3` 或 `.wav`），例如通过配置文件或预设映射表（如 `UID -> /01.mp3`）。
   * 刷同一张卡不重复从头播放（或按需设计防误触冷却时间）；换卡时平滑切换曲目。
2. **播放 / 暂停控制**：
   * 短按 `Play/Pause` 按键（`GPIO 27`），在播放与暂停状态之间切换。
3. **实时音量调节**：
   * 旋转 `B10K` 电位器（`GPIO 34`），平滑调节输出音量（支持静音到最大音量）。
4. **RGB 状态指示**：
   * **待机/就绪**：柔和蓝灯（或呼吸灯）。
   * **播放中**：绿灯常亮。
   * **已暂停**：黄灯（红+绿）常亮。
   * **异常（无 SD 卡 / 找不到文件）**：红灯闪烁。

---

## 5. 推荐技术栈与分步联调计划 (Bring-up Plan)

### 推荐开发环境与库
* **框架**：PlatformIO (`framework = arduino`, `platform = espressif32`)
* **推荐库**：
  * 音频解码与 I2S：`schreibfaul1/ESP32-audioI2S`（对 MAX98357A 和 SD 卡 MP3 解码支持极佳，内置软件音量控制）
  * NFC：`miguelbalboa/MFRC522`
  * 存储：ESP32 内置 `SD` & `SPI` 库

### 建议的渐进式测试步骤（避免直接写完整代码难以定位硬件问题）
1. **Step 1 - 基础 IO 自检**：编写测试程序，验证 RGB 三色依次点亮、串口打印 `GPIO 27` 按键状态及 `GPIO 34` 电位器 ADC 读数。
2. **Step 2 - microSD 单测**：挂载 FAT32 格式 SD 卡，串口打印根目录文件列表。
3. **Step 3 - MFRC522 单测**：在 SD 卡保持连接的状态下，验证能否稳定读取 NFC 卡片 UID（确认共用 SPI 无干扰）。
4. **Step 4 - I2S 音频单测**：从 SD 卡读取一首测试 MP3 并通过 MAX98357A 播放，验证音质、无爆音且音量可调。
5. **Step 5 - 完整业务集成**：整合 NFC 映射、按键启停、电位器调音与 RGB 状态机，完成最终 Demo 烧录与稳定性压测。