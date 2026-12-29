<div align="center">
  <h1>
    <img src="assets/images/logo.svg" alt="SoundKeeper Logo" width="52" height="52" align="absmiddle" />
    &nbsp;SoundKeeper
  </h1>

  <p>
    <a href="https://github.com/PluckWu/soundkeeper-nfc-player/stargazers"><img src="https://img.shields.io/github/stars/PluckWu/soundkeeper-nfc-player?style=flat&color=E25B2D" alt="GitHub Stars" /></a>
    <img src="https://img.shields.io/badge/Hardware-ESP32-1E293B?style=flat&logo=espressif&logoColor=white" alt="ESP32" />
    <img src="https://img.shields.io/badge/NFC-MFRC522-0EA5E9?style=flat" alt="NFC MFRC522" />
    <img src="https://img.shields.io/badge/Audio-I2S%20%2B%20Bluetooth%20A2DP-10B981?style=flat" alt="I2S + Bluetooth A2DP" />
    <img src="https://img.shields.io/badge/UI-Mobile%20Web%20UI-F59E0B?style=flat" alt="Mobile Web UI" />
  </p>

  <p>
    <strong>English</strong> &nbsp;·&nbsp; <a href="README.zh-CN.md">简体中文</a>
  </p>

  <h3>Drop a mini vinyl. Let the music play.</h3>

  <p>
    <i>One cannot be aware of the value of a Moment, until the moment becomes Memory.</i><br />
    A miniature retro turntable powered by ESP32 that turns physical NFC mini-vinyl discs into offline MP3 playback,<br />
    a classic Bluetooth speaker, LAN music search, and mood-based song discovery.
  </p>

  <p>
    <a href="#features--6-disc-interaction-design">Features</a> &nbsp;·&nbsp;
    <a href="#system-architecture">Architecture</a> &nbsp;·&nbsp;
    <a href="#hardware-overview">Hardware</a> &nbsp;·&nbsp;
    <a href="#quick-start">Quick Start</a> &nbsp;·&nbsp;
    <a href="#repository-structure">Structure</a> &nbsp;·&nbsp;
    <a href="#documentation">Docs</a>
  </p>
</div>

<br />

<p align="center">
  <img src="assets/images/hero_closed.jpg" alt="SoundKeeper Hardware Prototype" width="46%" />
  &nbsp;&nbsp;
  <img src="assets/images/nfc_records.jpg" alt="Six NFC Mini Vinyl Records" width="46%" />
</p>

---

## Features & 6-Disc Interaction Design

SoundKeeper maps **six physical 13.56 MHz NFC mini-vinyl discs** (`NTAG213`) to distinct audio experiences — all played through the built-in speaker via an `ESP32` + `MAX98357A` I²S amplifier:

| Disc | Mode | Behavior |
| :---: | :--- | :--- |
| **A / B / C** | **Local MP3** | Plays the bound track from the microSD card immediately with fade-in. Lifting the disc keeps playback running; swapping directly switches tracks; re-placing after a 1 s removal debounce restarts from 0:00. |
| **D** | **Bluetooth Speaker** | Switches into Classic Bluetooth A2DP Sink mode (`SoundKeeper-xxxx`) with a dual-tone connection chime. Dynamically hands off Wi-Fi memory so A2DP runs reliably on an ESP32 without PSRAM. |
| **E** | **LAN Search** | Prompts the active mobile Web UI (`http://192.168.4.1` or `http://soundkeeper.local`) to open search, allowing keyword lookup across the PC catalog (with automatic fallback to 6 built-in demo tracks on SD). |
| **F** | **Inspiration Picker** | Prompts for a short mood or scene phrase (e.g. *“雨后的校园”*) and automatically selects and plays the closest matching track. |

### Physical Controls & Feedback
- **Single Play/Pause Button (`GPIO 27`)**: Short-press to pause/resume; press after a track ends to replay from the start (no auto-loop).
- **Volume Potentiometer (`GPIO 34`)**: `B10K` rotary knob with ADC filtering and non-linear gain curve for smooth low-volume control.
- **RGB Status LED (`GPIO 16 / 17 / 21`)**: Warm white (ready / ended), green (playing), yellow (paused), blue (Bluetooth mode), double red flash (unbound / missing file), periodic red blink (hardware fault).
- **Power System**: `5V 2A` UPS module + physical toggle switch for battery operation and seamless USB-C pass-through charging.

<p align="center">
  <img src="assets/images/internal_wiring.jpg" alt="Internal Hardware Assembly" width="54%" />
  &nbsp;&nbsp;
  <img src="assets/images/web_ui_mobile.jpg" alt="Mobile Web Management UI" width="32%" />
</p>

---

## System Architecture

```mermaid
flowchart LR
    Phone["Mobile / Desktop Browser"] <-->|"Wi-Fi HTTP / mDNS"| ESP32["ESP32 Firmware"]
    PC["PC Catalog Server (Optional)"] <-->|"LAN HTTP :8765 / USB"| ESP32
    NFC["MFRC522 + NFC Discs"] -->|"SPI (VSPI)"| ESP32
    SD["microSD Card (MP3 + mappings.json)"] <-->|"SPI (VSPI)"| ESP32
    BT["Phone Bluetooth (A2DP Sink)"] -->|"Classic BT"| ESP32
    ESP32 -->|"I2S (44.1 kHz)"| AMP["MAX98357A + Dual 8Ω 3W Speakers"]
```

---

## Hardware Overview

Custom carrier PCB (`hardware/pcb/`) and 3D-printed retro turntable enclosure (`hardware/enclosure/`). Full BOM and engineering constraints are documented in [docs/hardware_handoff.md](docs/hardware_handoff.md).

| Peripheral | Module / Part | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| Shared SPI Bus | `MFRC522` + `microSD` | `SCK 18` / `MISO 19` / `MOSI 23` | Serialized in main loop |
| NFC Chip Select / Reset | `MFRC522` | `CS 5` / `RST 4` | External 10 kΩ pull-up on CS |
| microSD Chip Select | `microSD` module | `CS 32` | External 10 kΩ pull-up on CS |
| I²S Audio Amplifier | `MAX98357A` | `BCLK 26` / `LRC 25` / `DOUT 22` | Default 9 dB gain, mono mix |
| Play / Pause Button | Tactile switch | `GPIO 27` | Active LOW, `INPUT_PULLUP` |
| Volume Knob | `B10K` potentiometer | `GPIO 34` | `ADC1_CH6` + 0.1 µF filter |
| Status RGB LED | Through-hole RGB | `R 16` / `G 17` / `B 21` | 220 Ω resistors, LEDC PWM |
| Power | `5V 2A` UPS + toggle switch | `VIN 5V` / `GND` | USB-C charge & pass-through |

<p align="center">
  <img src="hardware/pcb/pcb_layout.png" alt="PCB Layout" width="46%" />
  &nbsp;&nbsp;
  <img src="hardware/enclosure/views/cad_shell.png" alt="Enclosure CAD" width="46%" />
</p>

---

## Quick Start

### 1. Generate Device Credentials
The firmware expects `SoundKeeper/keys.h` (gitignored so secrets stay local). Generate random keys with:

```bash
python tools/keys.py
```

Or copy the template manually:

```bash
cp SoundKeeper/keys.h.example SoundKeeper/keys.h
```

### 2. Build & Flash Firmware (`SoundKeeper/SoundKeeper.ino`)
- **Platform**: Arduino ESP32 Core `3.3.x`
- **Board Settings**: `ESP32 Dev Module`, `4MB` Flash, `Huge APP` partition scheme, `DIO`
- **Libraries**: `MFRC522`, `ESP8266Audio`
- **Firmware Modes** via `STANDALONE_MODE`:
  - `STANDALONE_MODE=0` (default): **Three-device wireless mode** — connects to a 2.4 GHz hotspot alongside the PC catalog server, with automatic fallback to SD demo tracks.
  - `STANDALONE_MODE=1`: **Standalone AP mode** — device hosts `SoundKeeper-8684` directly for phone + player use with no PC required.

You can also use the incremental build helper script (requires an existing `build-probe/` cache):

```bash
python tools/quick.py SoundKeeper                # Wireless mode
python tools/quick.py SoundKeeper --standalone   # Standalone AP mode
```

### 3. Rebuild Embedded Web UI (Optional)
Frontend sources live in `web/` (`original.html`, `body.html`, `client.js`). To compress and regenerate `SoundKeeper/page.h`:

```bash
python tools/page.py
```

### 4. Run Optional PC Companion Services
Install Python dependencies:

```bash
pip install -r requirements.txt
```

- **LAN Music Catalog Server** (port `8765`, auto-scans any `.mp3` added to `catalog/` using `Artist - Title.mp3`):
  ```bash
  python tools/music.py
  # or double-click 启动电脑曲库.cmd on Windows
  ```
- **USB Companion Bridge** (keeps mobile E/F selection working even while Bluetooth owns ESP32 Wi-Fi RAM):
  ```bash
  python tools/companion.py
  # or double-click 启动手机点歌_USB.cmd on Windows
  ```

### 5. Run Local Tests

```bash
python tools/test_music.py
python tools/test_link.py
```

---

## Repository Structure

```text
.
├── SoundKeeper/          # Main ESP32 firmware (ino + modular headers + keys.h.example)
├── probe/                # Hardware bring-up & pin diagnostics sketch
├── seed/                 # One-time SD card provisioning sketch
├── web/                  # Responsive mobile/desktop Web UI source
├── catalog/              # Built-in 6-track instrumental demo catalog + songs.json
├── tools/                # Build, packaging, PC server, USB bridge & test scripts
├── hardware/
│   ├── pcb/              # Schematic PDF/PNG, PCB layout image, EDA project file
│   └── enclosure/
│       ├── cad/          # STEP assembly/parts & SolidWorks source
│       ├── stl/          # Printable STL & 3MF models
│       └── views/        # Orthographic views & CAD preview
├── assets/images/        # Hardware prototype & UI showcase photos
├── docs/                 # Specifications, architecture, BOM/pinout & guides
├── 启动电脑曲库.cmd       # Windows launcher for PC catalog server
├── 启动手机点歌_USB.cmd   # Windows launcher for USB companion bridge
└── requirements.txt      # Python dependencies
```

---

## Documentation

| Document | Description |
| :--- | :--- |
| [docs/hardware_handoff.md](docs/hardware_handoff.md) | Hardware BOM, locked GPIO mapping, and firmware constraints |
| [docs/user_guide.md](docs/user_guide.md) | Setup, wireless configuration, SD maintenance, and flashing guide |
| [docs/demo_guide.md](docs/demo_guide.md) | End-to-end walkthrough for all six NFC discs and troubleshooting |
| [docs/spec_v2.md](docs/spec_v2.md) | V2.0 functional specification and 15-item acceptance checklist |
| [docs/architecture_v2.md](docs/architecture_v2.md) | V2.0 networking architecture, API design, and roadmap |
| [docs/prd_v1.md](docs/prd_v1.md) | V1.0 offline product requirements specification |
