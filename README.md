# NitroLight

Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops.

## Overview

NitroLight captures screen content in real time, analyzes the dominant colors, and applies them to your Acer Nitro keyboard RGB lighting. The application uses hardware-accelerated screen capture, advanced color extraction algorithms, and direct keyboard control to create an immersive ambient lighting experience.

## Features

- **Real-time screen capture** using DXGI Desktop Duplication and Windows Graphics Capture APIs
- **Advanced color extraction** with multiple algorithms including K-means clustering, histogram analysis, weighted average, HSV analysis, and CIELAB color space processing
- **Temporal smoothing** with exponential moving averages and scene change detection
- **Keyboard RGB control** supporting per-zone and per-key lighting on compatible Acer Nitro keyboards
- **Simulation backend** for development and testing without hardware
- **Configuration management** with JSON persistence and version migration
- **Cross-platform C++ core** with C# WPF/WinUI frontend

## Architecture

The project is organized into separate native C++ libraries and a managed C# frontend:

### Native C++ Libraries (static .lib files)
- **NitroLight.Core** - Color space conversions (RGB, HSV, CIELAB), utility functions
- **NitroLight.Capture** - Screen capture via DXGI Desktop Duplication and WGC Graphics Capture
- **NitroLight.Color** - Color extraction algorithms (K-means, histogram, weighted average, HSV/Lab analysis)
- **NitroLight.Keyboard** - Keyboard RGB control with simulation backend and Acer EC abstraction

### C# Frontend
- **NitroLight.App** - Main application entry point (WinUI 3 / WPF)
- **NitroLight.UI** - Views, view models, converters, and NitroSense-inspired theme
- **NitroLight.CppCLI** - C++/CLI wrapper for C# interop
- **NitroLightCLI** - Console application demonstrating native API usage

## Building

### Prerequisites
- Visual Studio 2022 with C++ Desktop Development workload
- .NET 8 SDK
- Windows 10 SDK 10.0.19041.0 or later
- CMake 3.20+
- Ninja build system

### Native Libraries
```cmd
build.ps1
```
Or manually:
```cmd
cmake -B build\native -DCMAKE_BUILD_TYPE=Debug
cmake --build build\native --config Debug
```

Output: `build\native\lib\Debug\NitroLight.*.lib`

### C# Application
```cmd
dotnet build src/NitroLight.App/NitroLight.App.csproj
```

### Console Test Application
```cmd
dotnet build src/NitroLight.Console/NitroLight.Console.csproj
dotnet run --project src/NitroLight.Console/NitroLight.Console.csproj
```

## Usage

### C++ Integration
Link against the static libraries and include the headers:
```cpp
#pragma comment(lib, "NitroLight.Core.lib")
#pragma comment(lib, "NitroLight.Capture.lib")
#pragma comment(lib, "NitroLight.Color.lib")
#pragma comment(lib, "NitroLight.Keyboard.lib")

#include "NitroLight.Core.hpp"
#include "NitroLight.Capture/ScreenCapture.hpp"
#include "NitroLight.Color/ColorExtraction.hpp"
#include "NitroLight.Keyboard/KeyboardInterface.hpp"
```

### C# via C++/CLI Wrapper
Build the wrapper project:
```cmd
cd src/NitroLight.CppCLI
msbuild NitroLight.CppCLI.vcxproj /p:Configuration=Debug /p:Platform=x64
```
Reference the generated `NitroLightWrapper.dll` in your C# project.

### C# via P/Invoke
Use the documented function signatures in `src/NitroLight.Console/Program.cs` for direct P/Invoke access.

## Color Extraction Algorithms

| Algorithm | Description |
|-----------|-------------|
| Dominant Color | Most frequent color cluster |
| Weighted Average | Brightness and saturation weighted mean |
| K-means Clustering | Configurable cluster count with spatial weighting |
| Histogram Analysis | HSV and luminance distribution analysis |
| Lab Color Space | Perceptually uniform color distance metrics |

## Configuration

Settings stored in `appsettings.json`:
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

## Keyboard Support

- **Simulation Backend**: Works on any system for development
- **Acer EC Backend**: Requires Acer Nitro laptop with compatible EC firmware
- **Per-zone RGB**: 4-zone keyboards (most Nitro models)
- **Per-key RGB**: Advanced models with full per-key control

## Known Issues

- **WinUI 3 XAML compilation** blocked by Windows App SDK environment issue (XamlCompiler.exe exits with code 1, no error output). This is an SDK/environment configuration issue, not a code problem.
- Shared library (DLL) build requires additional CMake configuration. Static libraries work correctly.

## License

MIT License - see LICENSE file for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Commit your changes
4. Submit a pull request

## Acknowledgments

- Windows Graphics Capture API
- DirectX Graphics Infrastructure (DXGI)
- CIELAB color space specifications
- Acer Nitro community for hardware documentation
