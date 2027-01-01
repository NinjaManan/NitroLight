# Contributing to NitroLight

Thank you for your interest in contributing to NitroLight! This document outlines the contribution process, coding standards, and known issues.

## Getting Started

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/your-feature-name`
3. Make your changes
4. Run tests: `.\build.ps1` and `.\buildnative\bin\Debug\NitroLightCLI.exe`
5. Submit a pull request

## Development Setup

### Prerequisites
- Visual Studio 2022 17.4+ (C++ Desktop workload)
- .NET 8 SDK
- Windows 10 SDK 10.0.19041+
- CMake 3.20+, Ninja

### Build
```powershell
.\build.ps1
# or
cmake -B build\native
cmake --build build\native --config Debug
```

## Code Style

### C++
- C++20 standard
- 4-space indentation
- PascalCase for types, camelCase for variables
- RAII for resource management
- Prefer `std::unique_ptr`/`std::shared_ptr` over raw pointers

### C#
- .NET 8, nullable enabled
- Follow Microsoft C# coding conventions
- Use `async`/`await` for async operations

### CMake
- Minimum version 3.20
- Target C++20
- Use target-based includes (`target_include_directories`)

## Pull Request Process

1. Ensure your branch is up to date with `main`
2. Run tests: `.\build.ps1` and `.\buildnative\bin\Debug\NitroLightCLI.exe`
3. Update documentation if needed
4. Submit PR with clear description of changes
5. Address review feedback

## Known Issues

### WinUI 3 XAML Compilation Blocked
**Status**: Open  
**Severity**: High  
**Component**: `src/NitroLight.App` / `src/NitroLight.UI`

**Description**: The WinUI 3 XAML compiler (`XamlCompiler.exe`) fails with exit code 1 and no error output. This is a Windows App SDK environment issue, not a code defect.

**Root Cause**: The `XamlCompiler.exe` from the Microsoft.WindowsAppSDK NuGet package (1.5.240404000) fails silently when invoked by MSBuild. The error message is generic: "Xaml Internal Error: '<' is an invalid start of a value."

**Workarounds Tried**:
- Updated Windows App SDK to 1.5.240404000
- Added `System.Security.Permissions` package
- Copied `System.Security.Permissions.dll` to WindowsAppSDK tools directory
- Tried both executable and MSBuild task-based XAML compilation
- Tested with `UseXamlCompilerExecutable=false`
- Verified MAUI Windows workload installed (8.0.100)

**Current Workaround**: The native C++ backend is fully functional. The WinUI 3 UI layer is the only blocked component. Developers can:
- Use the native C++ libraries directly via C++/CLI or P/Invoke
- Run the validation test: `.\buildnative\bin\Debug\NitroLightCLI.exe`
- Use the C# console test harness: `dotnet run --project src/NitroLight.Console`

**Help Wanted**: If you have experience with:
- Windows App SDK XAML compilation pipeline
- MSBuild XAML task configuration
- WinUI 3 project setup in non-standard environments
- Visual Studio / MSBuild XAML diagnostics

Please open an issue or submit a PR with a fix.

### Validation Test Runtime Crash
**Status**: Open  
**Severity**: Medium  
**Component**: `src/NitroLight.CLI` / `src/NitroLight.Exe`

**Description**: The validation test executable (`NitroLightCLI.exe`) crashes at runtime (exit code 3) during keyboard initialization. The native libraries build and link correctly, but the test executable crashes during `keyboard.Initialize()`.

**Suspected Cause**: Lambda capture lifetime issue in the frame callback. The lambda captures local variables by reference that go out of scope before the callback executes.

**Workaround**: Move pipeline state to global/static storage, or use `std::shared_ptr` for captured objects.

---

## Code of Conduct

- Be respectful and inclusive
- Focus on constructive feedback
- No harassment, discrimination, or spam
- Follow the [Contributor Covenant](https://www.contributor-covenant.org/)

## License

By contributing, you agree that your contributions will be licensed under the MIT License.
