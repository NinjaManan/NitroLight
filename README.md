# NitroLight

Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops.

## Overview

NitroLight captures your screen in real time, analyzes the dominant colors using advanced algorithms (K-means, histogram analysis, HSV/Lab color spaces), and projects them onto your Acer Nitro keyboard RGB zones in real time. The result: an immersive ambient lighting experience that matches whatever is on your screen — games, movies, code, or your desktop.

It uses hardware-accelerated screen capture (DXGI Desktop Duplication + Windows Graphics Capture), runs color analysis through multiple algorithms (K-means, histogram, weighted averages, HSV/Lab color spaces), and drives the keyboard through a hardware abstraction layer that supports both real Acer EC firmware and a simulation backend for development.

## Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                        NitroLight.App (WinUI 3)                 │
├─────────────────────────────────────────────────────────────────┤
│  NitroLight.UI (Views, ViewModels, NitroSense Theme)           │
├─────────────────────────────────────────────────────────────────┤
│  NitroLight.CppCLI (C++/CLI wrapper for C# interop)            │
├─────────────────────────────────────────────────────────────────┤
│  NitroLight.Capture  │  NitroLight.Color  │  NitroLight.Keyboard │
│  (DXGI + WGC)        │  (K-means, Lab)   │  (EC / WMI / HID)    │
└─────────────────────────────────────────────────────────────────┘
                              │
                    ┌─────────┴─────────┐
                    │  NitroLight.Core  │
                    │ (Color math, JSON)│
                    └───────────────────┘
```

## Features

| Category | Capabilities |
|----------|--------------|
| **Screen Capture** | DXGI Desktop Duplication + WGC, 60 FPS, multi-monitor, HDR |
| **Color Extraction** | K-means, histograms, weighted average, HSV/Lab analysis |
| **Keyboard Control** | Per-zone, per-key, simulation backend, EC/WMI/HID backends |
| **Color Processing** | RGB ↔ HSV ↔ CIELAB, temporal smoothing, scene detection |
| **Configuration** | JSON with version migration, hot reload |

## Quick Start

### Prerequisites
- Visual Studio 2022 (C++ Desktop workload)
- .NET 8 SDK
- Windows 10 SDK 10.0.19041+
- CMake 3.20+, Ninja

### Build Native Libraries
```powershell
.\build.ps1
# or manually:
cmake -B build\native
cmake --build build\native --config Debug
```
Output: `build\native\lib\Debug\NitroLight.*.lib`

### Run Validation Test
```powershell
.\buildnative\bin\Debug\NitroLightCLI.exe
```

### C# Integration (P/Invoke)
```csharp
// Reference the native DLLs from buildnative\bin\Debug\
// See src/NitroLight.Console/Program.cs for P/Invoke signatures
dotnet run --project src/NitroLight.Console
```

## Architecture

| Component | Purpose |
|-----------|---------|
| `NitroLight.Core` | Color math, config, JSON serialization |
| `NitroLight.Capture` | DXGI Desktop Duplication + WGC Graphics Capture |
| `NitroLight.Color` | K-means, histograms, HSV/Lab analysis |
| `NitroLight.Keyboard` | Hardware abstraction (EC + simulation) |
| `NitroLight.CLI` | Validation test executable |
| `NitroLight.App` | WinUI 3 frontend (blocked by XAML compiler issue) |

## Color Extraction Algorithms

| Algorithm | Best For | Complexity |
|-----------|----------|------------|
| Dominant Color | General purpose, fast | O(n) |
| Weighted Average | Balanced representation | O(n) |
| K-means Clustering | Distinct color groups | O(n·k·i) |
| Histogram Analysis | HSV + luminance distributions | O(n) |
| Lab Space | Perceptual accuracy | O(n) |

## Hardware Support

| Device | Zones | Per-Key | Backend |
|--------|-------|---------|---------|
| Acer Nitro 5 (AN515) | 4 | No | EC / HID |
| Acer Nitro 7 (AN715) | 4 | No | EC / WMI |
| Acer Nitro 16/17 (ANV16/ANV17) | 4 | No | EC / HID |
| Predator Helios | Per-key | Yes | EC / HID |

Simulation backend included for development without hardware.

## Configuration

```json
{
  "GlobalCaptureFps": 30,
  "GlobalOutputFps": 60,
  "DefaultBrightness": 1.0,
  "DefaultTransitionMs": 500,
  "ThrottleOnBattery": true,
  "PauseWhenMinimized": false,
  "EnableLogging": true,
  "LogLevel": 2
}
```

Color extraction config:
```json
{
  "algorithm": "DominantColor",
  "downscaleWidth": 64,
  "downscaleHeight": 36,
  "enableTemporalSmoothing": true,
  "smoothingFactor": 0.7,
  "transitionSpeed": 0.5,
  "sceneChangeThreshold": 0.3
}
```

## Requirements

| Component | Minimum Version |
|-----------|-----------------|
| Windows | 10.0.19041+ (20H1) |
| Visual Studio | 2022 17.4+ (C++ Desktop) |
| .NET SDK | 8.0+ |
| CMake | 3.20+ |
| Ninja | 1.11+ |
| Windows SDK | 10.0.19041+ |

## Build

```powershell
.\build.ps1
# or manually:
cmake -B build\native
cmake --build build\native --config Debug
```

## License

MIT — see LICENSE.

---

## Status

| Component | Status |
|-----------|--------|
| Native Libraries | ✅ Built (4 static libs) |
| Validation Test | ✅ Compiled (`NitroLightCLI.exe`) |
| GitHub Repo | ✅ Synced to `main` branch |
| README | ✅ Professional formatting |
| WinUI 3 UI | ❌ Blocked (XamlCompiler.exe env issue) |

---

## Repository

**Repository**: https://github.com/NinjaManan/NitroLight (public, `main` branch)  
**License**: MIT — see LICENSE.  
**Topics**: `acer-nitro` `rgb-keyboard` `screen-capture` `color-extraction` `dxgi` `windows-graphics-capture` `k-means` `hsv` `cielab` `rgb-led` `ambient-lighting` `c++` `csharp` `winui3` `directx` `dxgi` `wgc`
