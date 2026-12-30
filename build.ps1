    <#
.SYNOPSIS
    Build script for NitroLight project
.DESCRIPTION
    Builds the native C++ libraries and the C# WinUI 3 application
.PARAMETER Configuration
    Build configuration: Debug or Release (default: Release)
.PARAMETER Clean
    Clean build directory before building
.PARAMETER RunTests
    Run unit tests after build
.PARAMETER Package
    Create installer package after build
#>

param(
    [Parameter(Mandatory=$false)]
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',

    [Parameter(Mandatory=$false)]
    [switch]$Clean,

    [Parameter(Mandatory=$false)]
    [switch]$RunTests,

    [Parameter(Mandatory=$false)]
    [switch]$Package
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Definition
$buildDir = Join-Path $projectRoot "build"
$srcDir = Join-Path $projectRoot "src"

Write-Host "=== NitroLight Build Script ===" -ForegroundColor Cyan
Write-Host "Configuration: $Configuration" -ForegroundColor Yellow
Write-Host "Project Root: $projectRoot" -ForegroundColor Yellow

# Clean build directory if requested
if ($Clean -and (Test-Path $buildDir)) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir
}

# Create build directory
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

# ============================================================
# Build Native C++ Libraries with CMake
# ============================================================
Write-Host "`n=== Building Native C++ Libraries ===" -ForegroundColor Cyan

$cmakeBuildDir = Join-Path $buildDir "native"
New-Item -ItemType Directory -Force -Path $cmakeBuildDir | Out-Null

$vsPath = "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools"
$vcvarsPath = "$vsPath\VC\Auxiliary\Build\vcvars64.bat"

# Create a batch file to run the full native build in VS environment
$buildBatch = Join-Path $cmakeBuildDir "build_native.bat"
$batchContent = @"
@echo off
call "$vcvarsPath"
cd /d "$cmakeBuildDir"
cmake -G "Ninja" -DCMAKE_BUILD_TYPE=$Configuration "$projectRoot"
if errorlevel 1 exit /b 1
cmake --build . --config $Configuration
if errorlevel 1 exit /b 1
echo Native libraries built successfully!
"@

Set-Content -Path $buildBatch -Value $batchContent -Encoding ASCII
Write-Host "Running native build in VS environment..." -ForegroundColor Yellow
& $buildBatch
if ($LASTEXITCODE -ne 0) {
    Write-Error "Native build failed"
    exit $LASTEXITCODE
}

Write-Host "Native libraries built successfully!" -ForegroundColor Green

# ============================================================
# Build C# WinUI 3 Application
# ============================================================
Write-Host "`n=== Building C# Application ===" -ForegroundColor Cyan

Set-Location $projectRoot

# Restore NuGet packages
Write-Host "Restoring NuGet packages..." -ForegroundColor Yellow
& dotnet restore "src/NitroLight.App/NitroLight.App.csproj"
if ($LASTEXITCODE -ne 0) {
    Write-Error "NuGet restore failed"
    exit $LASTEXITCODE
}

# Build the application
Write-Host "Building C# application..." -ForegroundColor Yellow
$dotnetBuildArgs = @(
    "build",
    "src/NitroLight.App/NitroLight.App.csproj",
    "--configuration", $Configuration,
    "--no-restore"
)

& dotnet @dotnetBuildArgs
if ($LASTEXITCODE -ne 0) {
    Write-Error "C# build failed"
    exit $LASTEXITCODE
}

Write-Host "C# application built successfully!" -ForegroundColor Green

# ============================================================
# Copy native DLLs to output directory
# ============================================================
Write-Host "`n=== Copying Native DLLs ===" -ForegroundColor Cyan

$outputDir = Join-Path $projectRoot "src\NitroLight.App\bin\$Configuration\net8.0-windows10.0.19041.0\win10-x64\publish"
$nativeBinDir = Join-Path $cmakeBuildDir "bin"

if (Test-Path $nativeBinDir) {
    $dlls = Get-ChildItem -Path $nativeBinDir -Filter "NitroLight.*.dll" -Recurse
    foreach ($dll in $dlls) {
        $dest = Join-Path $outputDir $dll.Name
        Copy-Item -Path $dll.FullName -Destination $dest -Force
        Write-Host "Copied: $($dll.Name)" -ForegroundColor Gray
    }
} else {
    Write-Host "Native bin directory not found: $nativeBinDir" -ForegroundColor Red
}

# ============================================================
# Run Tests (if requested)
# ============================================================
if ($RunTests) {
    Write-Host "`n=== Running Tests ===" -ForegroundColor Cyan
    & dotnet test "src/NitroLight.App/NitroLight.App.csproj" --configuration $Configuration --no-build
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Tests failed"
        exit $LASTEXITCODE
    }
    Write-Host "All tests passed!" -ForegroundColor Green
}

# ============================================================
# Create Package (if requested)
# ============================================================
if ($Package) {
    Write-Host "`n=== Creating Installer Package ===" -ForegroundColor Cyan

    # Publish self-contained
    Write-Host "Publishing self-contained application..." -ForegroundColor Yellow
    $publishArgs = @(
        "publish",
        "src/NitroLight.App/NitroLight.App.csproj",
        "--configuration", $Configuration,
        "--runtime", "win10-x64",
        "--self-contained", "true",
        "--output", "publish",
        "-p:PublishSingleFile=false",
        "-p:IncludeNativeLibrariesForSelfExtract=true"
    )

    & dotnet @publishArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Publish failed"
        exit $LASTEXITCODE
    }

    Write-Host "Package created in: $outputDir" -ForegroundColor Green
}

Write-Host "`n=== Build Complete ===" -ForegroundColor Cyan
Write-Host "Output directory: $outputDir" -ForegroundColor Yellow