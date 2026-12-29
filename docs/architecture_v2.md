# 记忆刻录 SoundKeeper V2.0｜联网功能实现路线

## 1. 升级目标

保留 V1.0 的 NFC 刷卡播放、实体按键、音量旋钮和 LED 状态显示，在现有 ESP32、microSD、NFC 读卡模块及 MAX98357A 功放基础上增加：

- 手机/电脑通过网页管理曲库：上传、删除、重命名歌曲及录音。
- 无线修改实体唱片与歌曲、歌单的绑定关系，无需拔出 SD 卡。
- 支持合法网络音频直链播放及在线歌单连续播放。
- 可选：蓝牙音响模式、OTA 无线固件升级；正式音乐平台接入作为后续扩展。

## 2. 系统架构

```mermaid
flowchart TD
    A[手机 / 电脑网页] <-->|Wi-Fi / HTTP| B[ESP32 固件与 Web 服务]
    B <-->|SPI| C[microSD 曲库与绑定配置]
    D[NFC 唱片与读卡器] --> B
    E[互联网授权音频源] -->|HTTP / HTTPS| B
    B -->|I2S| F[MAX98357A 功放与扬声器]
```

原则上不新增硬件，复用已有网页前端及 V1.0 播放代码；实际联网并发能力需测试。

## 3. 分阶段实施

| 阶段 | 工作内容 | 验收标准 |
|---|---|---|
| ① 固件准备 | USB 数据线连接 ESP32，Arduino IDE 烧录；以最终 PCB 引脚和实际 NFC 模块为准 | 原 V1.0 功能全部正常 |
| ② Wi-Fi 连接 | 先实现 AP 热点模式，手机访问 `http://192.168.4.1`；再实现 STA 模式连接家庭路由器 | 手机可访问设备网页；STA 模式下设备可访问互联网 |
| ③ 曲库管理 | ESP32 搭建 HTTP 服务，对接已有前端，实现 SD 卡文件列表、分块上传、删除、重命名 | 不拔 SD 卡即可管理音乐 |
| ④ 唱片管理 | 读取当前 NFC UID，网页选择歌曲/歌单，更新 `mappings.json` | 换绑后刷卡播放新内容，无需重启 |
| ⑤ 在线播放 | 获取有权使用的音频直链，ESP32 联网缓冲、解码并经 I2S 输出；实现歌单顺序播放 | 手机离开后，设备仍可联网独立播放 |
| ⑥ 扩展 | OTA 固件升级、经典蓝牙 A2DP 音响模式、正式音乐平台授权接入 | 按需实现，不阻塞基础 V2.0 验收 |

## 4. 曲库管理与数据设计

建议 SD 卡目录：`/music/`、`/recordings/`、`/web/`、`/mappings.json`。手机录音可先使用系统录音工具，再上传兼容音频文件（网页内直接录音通常需要 HTTPS 安全上下文）。

建议后端接口：

| 接口 | 功能 |
|---|---|
| `GET /api/files` | 查询曲库 |
| `POST /api/files/upload` | 分块上传文件 |
| `DELETE /api/files` | 删除指定文件 |
| `POST /api/files/rename` | 重命名文件 |
| `GET /api/nfc/current` | 获取当前唱片 UID |
| `GET /api/mappings` | 查询绑定关系 |
| `POST /api/mappings` | 新增或修改绑定 |

绑定配置示例（在线地址为占位符）：

```json
{
  "04A1B2C3": {"type": "local", "path": "/music/song.mp3"},
  "04D4E5F6": {"type": "online", "url": "https://example.com/song.mp3"},
  "04AABBCC": {"type": "playlist", "tracks": [
    {"type": "local", "path": "/music/song.mp3"},
    {"type": "online", "url": "https://example.com/song2.mp3"}
  ]}
}
```

## 5. 在线音乐的实现方法

- **样机首选：** 使用公开授权或自己托管的 MP3 音频直链，先验证在线播放，再实现歌单绑定。
- **手机蓝牙模式：** 原经典 ESP32 支持 A2DP，可接收 iPhone 上网易云音乐、QQ 音乐等 App 的声音；但手机必须保持连接，且蓝牙本身不能按 NFC UID 任意指定平台歌曲。
- **正式平台接入：** 申请官方硬件音乐服务及授权，通过歌曲 ID/歌单 ID 获取可播放资源。网易云会员、普通分享链接不等于第三方设备播放授权；不依赖非官方外链作为稳定产品功能。

## 6. 参考代码与开发注意事项

- Wi-Fi、HTTP、SD：Arduino-ESP32 的 `WiFi.h`、`WebServer.h`、`SD.h`；[SDWebServer 示例](https://github.com/espressif/arduino-esp32/tree/master/libraries/WebServer/examples/SDWebServer)。
- JSON：[ArduinoJson](https://github.com/bblanchon/ArduinoJson)。
- 音频：[ESP8266Audio](https://github.com/earlephilhower/ESP8266Audio)，优先复用已验证的音频库；新版 ESP32-audioI2S 可能要求 PSRAM，需核对版本。
- 蓝牙：[ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP)；OTA 使用 Arduino-ESP32 自带更新功能，预留固件分区。
- SD 与 NFC 共用 SPI 时做好互斥；初版上传文件时暂停播放。上传采用临时文件，完成后再改名；绑定配置保留备份，避免断电损坏。
- 网页服务设置访问密码，限制上传路径与文件大小；不直接暴露到公网。联网时测试堆内存、音频缓冲、供电稳定性及断网恢复。

**实施优先级：先跑通原 PCB → Wi-Fi 网页访问 → SD 文件管理 → NFC 无线换绑 → 网络音频 → 在线歌单。** 暂不更换主控；若实际出现内存瓶颈，再评估 ESP32-S3 N16R8（注意其不支持经典蓝牙 A2DP）。上述为开发路线，未对最终硬件或代码进行实际联调验证；正式音乐平台授权和接口可用性需另行确认。
