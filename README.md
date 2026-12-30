# NitroLight

Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops.

## Overview

NitroLight is a production-quality Windows desktop application that synchronizes your Acer Nitro laptop's keyboard backlighting with the visual content displayed on your screen. It creates an ambient lighting experience similar to Philips Ambilight, Razer Chroma Ambient Awareness, and Corsair iCUE Murals, but specifically designed for Acer Nitro hardware.

## Features

- **Real-time Screen Capture**: Uses Windows.Graphics.Capture API (with DXGI Desktop Duplication fallback) for high-performance, low-latency screen capture
- **Intelligent Color Extraction**: Multiple algorithms including weighted average, HSV analysis, CIELAB K-means clustering, and dominant color detection
- **Temporal Smoothing**: Exponential moving averages with adaptive scene-change detection for fluid transitions
- **Multi-zone Support**: Spatial color mapping for keyboards with multiple independently controllable lighting zones
- **Multiple Lighting Modes**: Ambient Sync, Average Color, Dominant Color, Cinematic, Gaming, Static, Breathing, Reactive
- **Profile System**: Create, edit, and manage lighting profiles for different scenarios (Gaming, Movies, Desktop, etc.)
- **Native Windows UI**: WinUI 3 interface inspired by Acer NitroSense design language
- **System Tray Operation**: Runs in background with minimize-to-tray support
- **Hardware Abstraction**: Modular backend supporting Acer EC, WMI, HID, and simulation mode

## Architecture

```
NitroLight/
├── src/
│   ├── NitroLight.Core/          # Core types, color math, configuration
│   ├── NitroLight.Capture/       # Screen capture engine (Graphics Capture + Desktop Duplication)
│   ├── NitroLight.Color/         # Color extraction algorithms and temporal smoothing
│   ├── NitroLight.Keyboard/      # Keyboard hardware abstraction and Acer backends
│   ├── NitroLight.UI/            # WinUI 3 application (Views, ViewModels, Styles)
│   └── NitroLight.App/           # Application entry point
├── build/                        # Build output
├── tests/                        # Unit tests
├── CMakeLists.txt                # CMake build configuration
├── build.ps1                     # PowerShell build script
└── NitroLight.sln                # Visual Studio solution
```

## Requirements

- Windows 11 (10.0.19041+) x64
- Acer Nitro laptop with RGB keyboard
- Visual Studio 2022 with C++ and .NET workloads
- .NET 8 SDK
- Windows App SDK 1.5+
- CMake 3.20+

## Building

### Prerequisites

1. Install Visual Studio 2022 with:
   - Desktop development with C++
   - .NET desktop development
   - Windows App SDK development

2. Install .NET 8 SDK

3. Install CMake 3.20+

### Build with PowerShell

```powershell
# Release build
.\build.ps1 -Configuration Release

# Debug build with tests
.\build.ps1 -Configuration Debug -RunTests

# Create installer package
.\build.ps1 -Configuration Release -Package
```

### Build with CMake (Native only)

```bash
mkdir build
cd build
cmake -G "Visual Studio 17 2022" -A x64 ..
cmake --build . --config Release
```

### Build with Visual Studio

Open `NitroLight.sln` in Visual Studio 2022 and build the solution.

## Configuration

Configuration is stored in `%LOCALAPPDATA%\NitroLight\config.json`.

### Profiles

Default profiles included:
- **Default**: Balanced ambient lighting
- **Gaming**: Responsive, high FPS, low smoothing
- **Movies**: Smooth transitions, cinematic feel
- **Desktop**: Subtle, low intensity
- **Minimal**: Static dim color

## Hardware Compatibility

Tested on:
- Acer Nitro ANV16S-71 (16" 2024)
- Acer Nitro 5 (various models)

The application uses a hardware abstraction layer to support different Acer keyboard interfaces:
- Embedded Controller (EC) direct access (requires kernel driver)
- WMI interface
- HID interface
- Simulation mode (for development/testing)

## Development

### Project Structure

**Native Libraries (C++20):**
- `NitroLight.Core` - Shared types, color math, configuration management
- `NitroLight.Capture` - Screen capture via Graphics Capture API / Desktop Duplication
- `NitroLight.Color` - Color extraction algorithms, temporal smoothing
- `NitroLight.Keyboard` - Hardware abstraction, Acer backends

**Managed Application (C# / WinUI 3):**
- `NitroLight.UI` - Views, ViewModels, Styles (NitroSense-inspired theme)
- `NitroLight.App` - Application entry point

### Adding New Color Algorithms

1. Add algorithm to `ColorAlgorithm` enum in `NitroLight.Core.hpp`
2. Implement extraction logic in `ColorExtraction.cpp`
3. Register in `ColorExtractor::ExtractColors()`

### Adding New Keyboard Backends

1. Implement `IKeyboardBackend` interface
2. Add backend type to `HardwareBackend` enum
3. Register in `KeyboardManager::CreateBackend()`

## Performance Targets

- Capture: 30-60 FPS (configurable)
- Color processing: <5ms per frame
- Keyboard update: <10ms latency
- CPU usage: <2% idle, <5% active
- GPU usage: Minimal (compute shaders for downsampling)
- Memory: <50MB

## License

MIT License - see LICENSE file for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Run tests and verify build
5. Submit a pull request

## Acknowledgments

- Acer NitroSense for design inspiration
- Windows.Graphics.Capture API for screen capture
- WinUI 3 for native Windows UI
- Community reverse-engineering of Acer keyboard interfaces