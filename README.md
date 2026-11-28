# NOVA — AI Video & Real-Time iGPU Enhancer

<p align="center">
  <img src="ui/app_icon.png" width="128" height="128" alt="NOVA Logo" />
</p>

<p align="center">
  <strong>Ultra-Lightweight Real-Time Neural Frame Generation & Super-Resolution Engine for Integrated GPUs</strong>
</p>

<p align="center">
  <a href="https://github.com/snjaynegi/NOVA/releases"><img src="https://img.shields.io/badge/Release-v2.2.4-8b5cf6.svg?style=flat-square" alt="Release" /></a>
  <a href="https://github.com/snjaynegi/NOVA"><img src="https://img.shields.io/badge/DirectML-1.14+-d946ef.svg?style=flat-square" alt="DirectML" /></a>
  <a href="https://github.com/snjaynegi/NOVA"><img src="https://img.shields.io/badge/DirectX-11.0%20(SM%205.0)-38bdf8.svg?style=flat-square" alt="DirectX 11" /></a>
  <a href="https://github.com/snjaynegi/NOVA"><img src="https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011%20x64-10b981.svg?style=flat-square" alt="Windows" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="License" /></a>
</p>

---

## 📸 Application Preview

<p align="center">
  <img src="docs/screenshots/home.png" width="90%" alt="NOVA Home Dashboard" />
  <br>
  <em><strong>Home Dashboard</strong> — Desktop Capture (DXGI), PlayStation® / Console Remote, and Local Video Source Selection.</em>
</p>

<br>

<p align="center">
  <img src="docs/screenshots/cinema.png" width="90%" alt="NOVA Cinema Real-Time Player" />
  <br>
  <em><strong>Cinema Mode</strong> — Real-time 60 FPS live player with interactive split comparison and speed controls.</em>
</p>

<br>

<p align="center">
  <img src="docs/screenshots/node_graph.png" width="90%" alt="NOVA Professional Node Pipeline" />
  <br>
  <em><strong>Professional Node Pipeline</strong> — 4-stage neural pipeline, CAS Sharpness, and feathered HUD mask protection.</em>
</p>

---

## 🌟 Overview

**NOVA iGPU Enhancer** is a specialized real-time video and gameplay enhancement suite engineered specifically for **Integrated GPUs (iGPUs)** and low-power mobile platforms, including:
- **Intel® Iris® Xe Graphics** (80 EU / 96 EU)
- **Intel® Arc™ Graphics** (A-Series Mobile / Core Ultra Meteor Lake / Lunar Lake)
- **AMD Radeon™ 600M / 700M / 800M** (RDNA 2 / RDNA 3 iGPUs)

Unlike traditional AI upscalers and frame generation solutions (e.g., DLSS 3) that require heavy discrete GPUs with massive thermal and memory budgets, NOVA combines the **DirectML Execution Provider** with **SIMD Tiled Phase-Correlation Compute Shaders (inspired by Mob-FGSR and NeuFlow v2)**. It delivers smooth **30 FPS to 60+ FPS** motion interpolation and **720p to 1080p** super-resolution with near-zero latency, negligible VRAM overhead, and no visual ghosting.

---

## 🚀 Key Features

### 1. 🖥️ Ultra-Low Latency Desktop Capture (DXGI)
- Direct hardware surface duplication via DirectX 11 Desktop Duplication API (`IDXGIOutputDuplication`).
- Seamless ingestion for borderless windowed PC games (Minecraft, Valorant, CS:GO, Genshin Impact, GTA V) with minimum CPU/GPU overhead.

### 2. 🎮 PlayStation® & Console Remote Play Integration
- Dedicated capture profile for USB 3.0 HDMI UVC capture cards (Elgato Cam Link, Genki ShadowCast, AverMedia, generic HDMI capture cards) and **PS Remote Play**.
- Real-time motion synthesis and scaling for 30 FPS console titles (e.g., Bloodborne, Red Dead Redemption 2) up to fluid 60 FPS on your PC display.

### 3. 🧠 Neural Compute Shaders & DirectML AI
- **SIMD Tiled Phase-Correlation (SM 5.0):** Dispatches $16\times16$ macroblock compute shaders across GPU execution units to calculate bilinear optical flow vectors without demanding heavy neural flow backbones.
- **Feathered HUD Exclusion Masking:** Intelligent temporal mask that dynamically isolates static UI text, crosshairs, and mini-maps, preventing ghosting artifacts and HUD blurring.
- **DirectML Super-Resolution:** Hardware-accelerated neural spatial upscaler supporting $1.33\times$, $1.50\times$, $1.75\times$, and $2.00\times$ (1080p target) factors.
- **Contrast Adaptive Sharpness (CAS):** 0% to 100% fine edge and texture enhancement filter.

### 4. 🎬 Cinema Player & Live Split Preview
- Interactive side-by-side **Compare** slider to inspect raw vs. neural enhanced frames in real time.
- Integrated synthetic benchmark demo reel, variable playback speeds (`1.0x`, `1.5x`, `2.0x`), and borderless fullscreen mode.

### 5. 🎨 Colour Grading & HDR Tonemapping
- Live transfer function switching between `Rec. 709 (SDR)`, `DCI-P3`, and `BT.2020 (HDR)`.
- Intelligent AI SDR-to-HDR dynamic range expansion, chroma saturation controls, and shadow detail retention.

### 6. ⚡ Standalone & Non-Intrusive
- Completely portable single executable (`NOVA-iGPU-Enhancer.exe`) — no installation, registry writes, or administrative rights required.
- Global system hotkey (**`Ctrl + Shift + V`**) for instant background activation and deactivation during gameplay.

---

## 📊 Pipeline Architecture

```mermaid
flowchart LR
    A["Raw Frame\n(720p @ 30 FPS)"] --> B["DX11 DXGI / UVC Capture"]
    B --> C["NOVA-FG Compute Shader\n(SIMD Phase-Correlation & HUD Mask)"]
    C --> D["DirectML Super-Resolution\n(2.0x AI Upscaler)"]
    D --> E["Enhanced Frame\n(1080p @ 60 FPS / 16.4 ms)"]
```

---

## ⚡ Performance Benchmark (Intel Iris Xe 96 EU @ 28W)

| Metric | Native (Unenhanced) | NOVA Pipeline (v2.2.4) |
| :--- | :--- | :--- |
| **Input Resolution** | 1280 × 720 (720p) | 1280 × 720 (720p) |
| **Output Presentation** | 1280 × 720 (720p) | **1920 × 1080 (1080p)** |
| **Display Framerate** | ~31.0 FPS | **60.2 FPS (Fluid 2x)** |
| **Frame Time / Latency** | 32.2 ms | **16.4 ms** |
| **iGPU VRAM Utilization** | ~1.1 GB | **~1.4 GB (DirectML + Swapchain)** |

---

## 🛠️ System Requirements

| Component | Minimum | Recommended |
| :--- | :--- | :--- |
| **Operating System** | Windows 10 (64-bit, Build 19041+) | Windows 11 (64-bit, Version 22H2+) |
| **Processor / iGPU** | Intel Core 11th Gen (Iris Xe 80 EU) / AMD Ryzen 5000 | Intel 12th/13th/14th Gen (Iris Xe 96 EU / Arc) / Ryzen 7000+ |
| **System RAM** | 8 GB LPDDR4x | 16 GB Dual-Channel LPDDR5 / DDR5 |
| **Graphics API** | DirectX 11 (Feature Level 11.0) | DirectML 1.12+ & DirectX 11 Hardware Support |
| **Web Runtime** | Microsoft Edge WebView2 Runtime | Microsoft Edge WebView2 Runtime (Pre-installed on Win 10/11) |

---

## 📥 Quick Start & Usage

1. Download the latest release from the [Releases](https://github.com/snjaynegi/NOVA/releases) page.
2. Extract and run **`NOVA-iGPU-Enhancer.exe`**.
3. Select your input source:
   - **Desktop Capture (DXGI)** for PC games.
   - **PlayStation / Console Remote** for capture cards.
   - **Local Video File** for offline video files.
4. Click **`⚡ RUN PIPELINE`** or press **`Ctrl + Shift + V`** to activate real-time enhancement.
5. Refer to the comprehensive **[NOVA User Manual (PDF)](NOVA_User_Manual.pdf)** for an in-depth walkthrough.

---

## ⌨️ Keyboard Shortcuts

| Shortcut | Description | Scope |
| :--- | :--- | :--- |
| `Ctrl + Shift + V` | Toggle AI Pipeline (Start / Stop) | Global (System-wide) |
| `Esc` | Minimize application window | In-App |
| `Alt + Enter` | Toggle Fullscreen mode | Cinema Player |
| `Space` | Play / Pause playback | Local Video Player |

---

## 🔧 Building from Source

### Prerequisites
- Visual Studio 2022 (with "Desktop development with C++" workload)
- CMake 3.20+
- Windows 10/11 SDK (10.0.22000.0+)

### Build Steps
```bash
# Clone the repository
git clone https://github.com/snjaynegi/NOVA.git
cd NOVA

# Generate CMake build solution
cmake -B build -S .

# Build Release binary with MSBuild
cmake --build build --config Release
```

The resulting binary will be output to `build/Release/NOVA_iGPU_Enhancer.exe` and copied automatically to `NOVA-iGPU-Enhancer.exe`.

---

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

---

<p align="center">
  <sub>Developed with ❤️ for high-performance mobile PC gaming & AI rendering.</sub>
</p>
