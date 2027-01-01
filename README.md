<div align="center">
  <img src="assets/logo.svg" alt="NitroLight Logo" width="120" height="120">
  
  <h1>NitroLight</h1>
  <p><strong>Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops</strong></p>
  
  <p>
    <a href="https://github.com/NinjaManan/NitroLight/actions"><img src="https://github.com/NinjaManan/NitroLight/actions/workflows/ci.yml/badge.svg" alt="Build Status"></a>
    <a href="https://github.com/NinjaManan/NitroLight/blob/main/LICENSE"><img src="https://img.shields.io/github/license/NinjaManan/NitroLight" alt="License"></a>
    <img src="https://img.shields.io/badge/platform-Windows%2010%2B-blue" alt="Platform">
    <img src="https://img.shields.io/badge/C%2B%2B-20-blue" alt="C++20">
    <img src="https://img.shields.io/badge/.NET-8.0-purple" alt=".NET 8">
  </p>
</div>

---

**NitroLight** captures your screen in real time, analyzes the dominant colors using advanced algorithms (K-means, histogram analysis, HSV/Lab color spaces), and projects them onto your Acer Nitro keyboard RGB zones in real time. The result: an immersive ambient lighting experience that reacts to whatever's on your screen — games, movies, code, or your desktop.

---

## ✨ Features

<table>
<tr>
<td width="50%">
<h3>🎮 Screen Capture</h3>
<ul>
<li>Windows Graphics Capture (WGC) API</li>
<li>DXGI Desktop Duplication fallback</li>
<li>60 FPS hardware-accelerated capture</li>
<li>Multi-monitor support</li>
<li>HDR capture support</li>
</ul>
</td>
<td width="50%">
<h3>🎨 Color Intelligence</h3>
<ul>
<li>K-means clustering (configurable clusters)</li>
<li>Histogram analysis (HSV + luminance)</li>
<li>Weighted average (saturation/luminance)</li>
<li>CIELAB perceptual color space</li>
<li>Spatial grid extraction (4×2 grid)</li>
</ul>
</td>
</tr>
<tr>
<td>
<h3>⌨️ Keyboard Control</h3>
<ul>
<li>4-zone RGB (most Nitro models)</li>
<li>Per-key RGB (advanced models)</li>
<li>Simulation backend (dev without hardware)</li>
<li>Acer EC / WMI / HID backends</li>
<li>Temporal smoothing (EMA + scene detection)</li>
</ul>
</td>
<td>
<h3>⚙️ Developer Experience</h3>
<ul>
<li>Static C++ libraries + C++/CLI wrapper</li>
<li>P/Invoke signatures for C#</li>
<li>JSON config with version migration</li>
<li>CMake + Ninja build system</li>
<li>Comprehensive test suite</li>
</ul>
</td>
</tr>
</table>

---

## 🏗 Architecture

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

---

## 🚀 Quick Start

### Prerequisites
- **Visual Studio 2022** (C++ Desktop workload)
- **.NET 8 SDK** + **Windows 10 SDK 10.0.19041+**
- **CMake 3.20+**, **Ninja**
- **Windows 10 SDK 10.0.19041+**

### Build Native Libraries
```powershell
# One-liner
.\build.ps1

# Or manually:
cmake -B build\native -DCMAKE_BUILD_TYPE=Debug
cmake --build build\native --config Debug
# Output: build\native\lib\Debug\NitroLight.*.lib
```

### Run Validation Test
```powershell
cd buildnative\bin\Debug
.\NitroLightCLI.exe
```

### C# Integration (via P/Invoke)
```csharp
// Reference the native DLLs from buildnative\bin\Debug\
// See src/NitroLight.Console/Program.cs for P/Invoke signatures
dotnet run --project src/NitroLight.Console
```

---

## 🎨 Color Extraction Algorithms

| Algorithm | Best For | Complexity |
|-----------|----------|------------|
| **Dominant Color** | General purpose, fast | O(n) |
| **Weighted Average** | Balanced representation | O(n) |
| **K-means Clustering** | Distinct color groups | O(n·k·i) |
| **Histogram (HSV)** | Hue distribution analysis | O(n) |
| **Lab Space (CIELAB)** | Perceptual accuracy | O(n) |
| **Saturation Weighted** | Vivid colors priority | O(n) |

---

## 🎮 Hardware Support

| Device | Zones | Per-Key | Backend |
|--------|-------|---------|---------|
| Acer Nitro 5 (AN515) | 4 | ❌ | EC / HID |
| Acer Nitro 7 (AN715) | 4 | ❌ | EC / WMI |
| Acer Nitro 16/17 (ANV16/ANV17) | 4 | ❌ | EC / HID |
| Predator Helios | Per-key | ✅ | EC / HID |

> **Simulation backend** included for development without hardware.

---

## 📦 Project Structure

```
NitroLight/
├── assets/                 # Logo, icons
├── buildnative/            # CMake build output (lib/, bin/)
├── src/
│   ├── NitroLight.Core/           # Color math, config, JSON
│   ├── NitroLight.Capture/        # DXGI + WGC screen capture
│   ├── NitroLight.Color/          # K-means, HSV/Lab, spatial
│   ├── NitroLight.Keyboard/       # EC/WMI/HID + simulation
│   ├── NitroLight.Core/           # Color math, config, JSON
│   ├── NitroLight.CLI/            # Validation test executable
│   ├── NitroLight.Console/        # C# test harness (P/Invoke)
│   ├── NitroLight.CppCLI/         # C++/CLI wrapper for C#
│   ├── NitroLight.UI/             # WinUI 3 views, ViewModels
│   └── NitroLight.App/            # Main entry (WinUI 3)
├── buildnative/           # CMake build output (gitignored)
├── assets/                # Logo, icons
├── .github/workflows/     # CI/CD
├── CMakeLists.txt
├── build.ps1
├── LICENSE
└── README.md
```

---

## ⚙️ Configuration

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

**Color Extraction Config:**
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

---

## 🧪 Testing

```powershell
# Run validation test (native executable)
.\buildnative\bin\Debug\NitroLightCLI.exe

# Run C# test harness
dotnet run --project src/NitroLight.Console
```

---

## 📋 Requirements

| Component | Minimum Version |
|-----------|-----------------|
| Windows | 10.0.19041+ (20H1) |
| Visual Studio | 2022 17.4+ (C++ Desktop) |
| .NET SDK | 8.0+ |
| CMake | 3.20+ |
| Ninja | 1.11+ |
| Windows SDK | 10.0.19041+ |

---

## 🗺 Roadmap

- [ ] Per-key RGB support (advanced models)
- [ ] Linux support (OpenRGB backend)
- [ ] Audio-reactive mode
- [ ] Game-specific profiles
- [ ] WinUI 3 app store packaging
- [ ] Razer/Logitech/Corsair backends

---

## 🤝 Contributing

1. Fork the repo
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing-feature`)
5. Open Pull Request

---

## 📄 License

MIT License — see [LICENSE](LICENSE) for details.

---

## 🙏 Acknowledgments

- [Windows Graphics Capture API](https://docs.microsoft.com/windows/win32/wgc/)
- [DXGI Desktop Duplication](https://docs.microsoft.com/windows/win32/dxgi/desktop-dup-api)
- [OpenRGB](https://openrgb.org/) — inspiration for hardware abstraction
- [WinUI 3](https://github.com/microsoft/WinUI-3) — modern Windows UI

---

<div align="center">
  <sub>Built with ❤️ for the Acer Nitro community</sub>
  <br>
  <a href="https://github.com/NinjaManan/NitroLight/issues">Report Bug</a> •
  <a href="https://github.com/NinjaManan/NitroLight/discussions">Discussions</a> •
  <a href="https://github.com/NinjaManan/NitroLight/pulls">Pull Requests</a>
</div>
