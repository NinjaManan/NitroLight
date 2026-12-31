# NitroLight

Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops.

## What it does

NitroLight captures your screen in real time, figures out the dominant colors, and projects them onto your Acer Nitro keyboard. The result is an ambient lighting effect that matches whatever you're looking at — games, videos, code, whatever.

It uses hardware-accelerated screen capture (DXGI Desktop Duplication + Windows Graphics Capture), runs color analysis through multiple algorithms (K-means, histogram, weighted averages, HSV/Lab space), and drives the keyboard through a hardware abstraction layer that supports both real Acer EC firmware and a simulation backend for development.

## Architecture

```
src/
├── NitroLight.Core/         Color space math, config, utilities
├── NitroLight.Capture/      DXGI Desktop Duplication + WGC
├── NitroLight.Color/        K-means, histograms, HSV/Lab analysis
├── NitroLight.Keyboard/     Hardware abstraction (EC + simulation)
├── NitroLight.CLI/          Console demo linking native libs
├── NitroLight.Console/      C# test harness
├── NitroLight.CppCLI/       C++/CLI wrapper for C# interop
├── NitroLight.UI/           Views, viewmodels, NitroSense theme
└── NitroLight.App/          Main entry point (WinUI 3 / WPF)
```

## Build

### Prerequisites
- Visual Studio 2022 (C++ Desktop workload)
- .NET 8 SDK
- Windows 10 SDK 10.0.19041+
- CMake 3.20+, Ninja

### Native libraries
```powershell
.\build.ps1
# or manually:
cmake -B build\native
cmake --build build\native --config Debug
```
Output: `build\native\lib\Debug\NitroLight.*.lib`

### C# application
```powershell
dotnet build src/NitroLight.App/NitroLight.App.csproj
```

### Console test
```powershell
dotnet run --project src/NitroLight.Console
```

## Usage

### C++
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

### C# via C++/CLI
```cmd
cd src/NitroLight.CppCLI
msbuild NitroLight.CppCLI.vcxproj /p:Configuration=Debug /p:Platform=x64
```
Reference the generated `NitroLightWrapper.dll`.

### C# via P/Invoke
See `src/NitroLight.Console/Program.cs` for DllImport signatures.

## Color extraction

| Algorithm | Description |
|-----------|-------------|
| Dominant | Most frequent cluster |
| Weighted | Brightness/saturation weighted mean |
| K-means | Configurable clusters, spatial weighting |
| Histogram | HSV + luminance distributions |
| Lab space | Perceptually uniform distance |

## Config (appsettings.json)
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

## Keyboard support
- Simulation backend (works everywhere, for dev)
- Acer EC firmware (real hardware)
- 4-zone (most Nitro models)
- Per-key RGB (advanced models)

## Known issues
- WinUI 3 XAML compilation blocked by Windows App SDK environment (XamlCompiler.exe exits code 1 silently). Static libs work; UI is separate.
- Shared library build needs CMake fixes; static libs work fine.

## License
MIT — see LICENSE.
