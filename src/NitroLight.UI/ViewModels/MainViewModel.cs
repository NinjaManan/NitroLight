namespace NitroLight.UI.ViewModels;

using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Runtime.CompilerServices;
using System.Text.Json;
using System.Threading.Tasks;
using System.Windows.Input;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using Microsoft.UI.Dispatching;
using NitroLight.UI.Models;
using Windows.Storage;
using Windows.System;

/// <summary>
/// Navigation page enumeration
/// </summary>
public enum NavigationPage
{
    Dashboard,
    AmbientLighting,
    ColorConfiguration,
    Profiles,
    DeviceInfo,
    Settings
}

/// <summary>
/// Main application view model
/// </summary>
public partial class MainViewModel : ObservableObject
{
    private readonly DispatcherQueue _dispatcherQueue;
    private readonly string _configPath;

    [ObservableProperty] private NavigationPage _currentPage = NavigationPage.Dashboard;
    [ObservableProperty] private bool _isAmbientEnabled;
    [ObservableProperty] private bool _isCapturing;
    [ObservableProperty] private string _connectionStatus = "Disconnected";
    [ObservableProperty] private string _currentModeText = "Off";
    [ObservableProperty] private ColorRGB _currentScreenColor;
    [ObservableProperty] private ColorRGB _currentKeyboardColor;
    [ObservableProperty] private ColorRGB _previewColor;
    [ObservableProperty] private uint _currentCaptureFps;
    [ObservableProperty] private uint _currentOutputFps;
    [ObservableProperty] private byte _currentBrightness = 255;
    [ObservableProperty] private Profile? _activeProfile;
    [ObservableProperty] private MonitorInfo? _selectedMonitor;
    [ObservableProperty] private KeyboardCapabilities? _keyboardCapabilities;
    [ObservableProperty] private KeyboardStatus? _keyboardStatus;
    [ObservableProperty] private CaptureStats? _captureStats;
    [ObservableProperty] private ExtractedColors? _extractedColors;
    [ObservableProperty] private SpatialColorGrid? _spatialColors;
    [ObservableProperty] private SystemInfo? _systemInfo;
    [ObservableProperty] private bool _isSimulationMode;
    [ObservableProperty] private string _lastError = "";
    [ObservableProperty] private bool _showError;

    // Collections
    public ObservableCollection<MonitorInfo> Monitors { get; } = new();
    public ObservableCollection<Profile> Profiles { get; } = new();
    public ObservableCollection<LightingMode> AvailableModes { get; } = new();
    public ObservableCollection<ColorAlgorithm> AvailableAlgorithms { get; } = new();
    public ObservableCollection<CaptureBackend> AvailableBackends { get; } = new();

    // Commands
    public ICommand NavigateCommand { get; }
    public ICommand ToggleAmbientCommand { get; }
    public ICommand ApplyProfileCommand { get; }
    public ICommand SaveProfileCommand { get; }
    public ICommand DeleteProfileCommand { get; }
    public ICommand DuplicateProfileCommand { get; }
    public ICommand RefreshMonitorsCommand { get; }
    public ICommand RefreshDevicesCommand { get; }
    public ICommand OpenSettingsCommand { get; }
    public ICommand OpenDiagnosticsCommand { get; }
    public ICommand MinimizeToTrayCommand { get; }
    public ICommand ExitApplicationCommand { get; }
    public ICommand TestKeyboardColorCommand { get; }
    public ICommand StartCaptureCommand { get; }
    public ICommand StopCaptureCommand { get; }

    // Native interop (will be implemented via P/Invoke)
    private IntPtr _nativeHandle = IntPtr.Zero;

    public MainViewModel()
    {
        _dispatcherQueue = DispatcherQueue.GetForCurrentThread();
        _configPath = GetConfigPath();

        // Initialize collections
        InitializeEnums();

        // Create commands
        NavigateCommand = new RelayCommand<NavigationPage>(NavigateTo);
        ToggleAmbientCommand = new RelayCommand(ToggleAmbient);
        ApplyProfileCommand = new RelayCommand<Profile>(ApplyProfile);
        SaveProfileCommand = new RelayCommand(SaveProfile);
        DeleteProfileCommand = new RelayCommand<Profile>(DeleteProfile);
        DuplicateProfileCommand = new RelayCommand<Profile>(DuplicateProfile);
        RefreshMonitorsCommand = new RelayCommand(RefreshMonitorsAsync);
        RefreshDevicesCommand = new RelayCommand(RefreshDevicesAsync);
        OpenSettingsCommand = new RelayCommand(() => NavigateTo(NavigationPage.Settings));
        OpenDiagnosticsCommand = new RelayCommand(() => NavigateTo(NavigationPage.DeviceInfo));
        MinimizeToTrayCommand = new RelayCommand(MinimizeToTray);
        ExitApplicationCommand = new RelayCommand(ExitApplication);
        TestKeyboardColorCommand = new RelayCommand<ColorRGB>(TestKeyboardColor);
        StartCaptureCommand = new RelayCommand(StartCapture);
        StopCaptureCommand = new RelayCommand(StopCapture);

        // Load configuration
        LoadConfigurationAsync();

        // Initialize native engine
        InitializeNativeEngine();

        // Start UI update timer
        StartUpdateTimer();
    }

    private void InitializeEnums()
    {
        foreach (LightingMode mode in Enum.GetValues<LightingMode>())
            AvailableModes.Add(mode);

        foreach (ColorAlgorithm algo in Enum.GetValues<ColorAlgorithm>())
            AvailableAlgorithms.Add(algo);

        foreach (CaptureBackend backend in Enum.GetValues<CaptureBackend>())
            AvailableBackends.Add(backend);
    }

    private string GetConfigPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        var configDir = Path.Combine(localAppData, "NitroLight");
        Directory.CreateDirectory(configDir);
        return Path.Combine(configDir, "config.json");
    }

    private void InitializeNativeEngine()
    {
        try
        {
            // Initialize native components via P/Invoke
            // This would call into the C++ libraries
            _nativeHandle = NativeMethods.NitroLight_Initialize();

            if (_nativeHandle != IntPtr.Zero)
            {
                // Set up callbacks
                NativeMethods.NitroLight_SetFrameCallback(_nativeHandle, OnFrameCaptured);
                NativeMethods.NitroLight_SetColorCallback(_nativeHandle, OnColorExtracted);
                NativeMethods.NitroLight_SetStatusCallback(_nativeHandle, OnStatusUpdate);
                NativeMethods.NitroLight_SetErrorCallback(_nativeHandle, OnError);

                // Get initial monitor list
                RefreshMonitors();

                // Try to connect to keyboard
                RefreshDevices();
            }
            else
            {
                // Fallback to simulation mode
                IsSimulationMode = true;
                StartSimulationMode();
            }
        }
        catch (Exception ex)
        {
            LastError = $"Failed to initialize native engine: {ex.Message}";
            ShowError = true;
            IsSimulationMode = true;
            StartSimulationMode();
        }
    }

    private void StartSimulationMode()
    {
        // Create mock data for testing UI
        Monitors.Add(new MonitorInfo
        {
            Id = 1,
            Name = "Primary Display",
            DeviceName = "DISPLAY1",
            Width = 1920,
            Height = 1080,
            RefreshRate = 144,
            IsPrimary = true
        });
        SelectedMonitor = Monitors.First();

        // Create default profiles
        CreateDefaultProfiles();

        // Mock keyboard capabilities
        KeyboardCapabilities = new KeyboardCapabilities
        {
            DeviceId = "SIMULATION_KEYBOARD",
            ModelName = "Nitro ANV16S-71 (Simulated)",
            ZoneCount = 4,
            KeyCount = 104,
            SupportsPerKey = true,
            SupportsMultiZone = true,
            SupportsBrightness = true,
            HardwareBackend = "Simulation"
        };
        KeyboardCapabilities.Zones.Add(new KeyboardZone { Index = 0, Name = "Left", KeyCount = 25, IsControllable = true });
        KeyboardCapabilities.Zones.Add(new KeyboardZone { Index = 1, Name = "Center", KeyCount = 25, IsControllable = true });
        KeyboardCapabilities.Zones.Add(new KeyboardZone { Index = 2, Name = "Right", KeyCount = 25, IsControllable = true });
        KeyboardCapabilities.Zones.Add(new KeyboardZone { Index = 3, Name = "Function", KeyCount = 25, IsControllable = true });

        ConnectionStatus = "Simulated";
        IsCapturing = true;
        CurrentCaptureFps = 30;
        CurrentOutputFps = 60;
    }

    private void CreateDefaultProfiles()
    {
        var defaultProfile = new Profile("default", "Default")
        {
            Description = "Balanced ambient lighting",
            Mode = LightingMode.AmbientSync,
            Algorithm = ColorAlgorithm.DominantColor,
            Intensity = 1.0f,
            Brightness = 1.0f,
            Saturation = 1.0f,
            TransitionSpeed = 0.5f,
            Smoothing = 0.7f,
            CaptureFps = 30,
            OutputFps = 60
        };

        var gamingProfile = new Profile("gaming", "Gaming")
        {
            Description = "Responsive lighting for gaming",
            Mode = LightingMode.Gaming,
            Algorithm = ColorAlgorithm.DominantColor,
            Intensity = 1.2f,
            Brightness = 1.0f,
            Saturation = 1.1f,
            TransitionSpeed = 0.8f,
            Smoothing = 0.3f,
            CaptureFps = 60,
            OutputFps = 60
        };

        var moviesProfile = new Profile("movies", "Movies")
        {
            Description = "Smooth transitions for video content",
            Mode = LightingMode.Cinematic,
            Algorithm = ColorAlgorithm.LabAnalysis,
            Intensity = 1.0f,
            Brightness = 0.9f,
            Saturation = 1.0f,
            TransitionSpeed = 0.2f,
            Smoothing = 0.9f,
            CaptureFps = 30,
            OutputFps = 30
        };

        var desktopProfile = new Profile("desktop", "Desktop")
        {
            Description = "Subtle lighting for desktop use",
            Mode = LightingMode.AverageColor,
            Algorithm = ColorAlgorithm.WeightedAverage,
            Intensity = 0.5f,
            Brightness = 0.6f,
            Saturation = 0.8f,
            TransitionSpeed = 0.4f,
            Smoothing = 0.8f,
            CaptureFps = 15,
            OutputFps = 30
        };

        var minimalProfile = new Profile("minimal", "Minimal")
        {
            Description = "Minimal lighting",
            Mode = LightingMode.Static,
            Algorithm = ColorAlgorithm.DominantColor,
            StaticColor = new ColorRGB(64, 64, 64),
            Brightness = 0.3f,
            Intensity = 0.3f
        };

        Profiles.Add(defaultProfile);
        Profiles.Add(gamingProfile);
        Profiles.Add(moviesProfile);
        Profiles.Add(desktopProfile);
        Profiles.Add(minimalProfile);

        ActiveProfile = defaultProfile;
    }

    private async void LoadConfigurationAsync()
    {
        try
        {
            if (File.Exists(_configPath))
            {
                var json = await File.ReadAllTextAsync(_configPath);
                var config = JsonSerializer.Deserialize<AppConfig>(json);
                if (config != null)
                {
                    ApplyConfiguration(config);
                }
            }
        }
        catch (Exception ex)
        {
            LastError = $"Failed to load configuration: {ex.Message}";
            ShowError = true;
        }
    }

    private void ApplyConfiguration(AppConfig config)
    {
        // Apply profiles
        Profiles.Clear();
        foreach (var profile in config.Profiles)
            Profiles.Add(profile);

        ActiveProfile = Profiles.FirstOrDefault(p => p.Id == config.ActiveProfileId) ?? Profiles.FirstOrDefault();

        // Apply monitors
        Monitors.Clear();
        foreach (var monitor in config.Monitors)
            Monitors.Add(monitor);

        SelectedMonitor = Monitors.FirstOrDefault(m => m.Id == config.CaptureConfig.MonitorId) ?? Monitors.FirstOrDefault();

        // Apply settings
        // ... other settings
    }

    private async void SaveConfigurationAsync()
    {
        try
        {
            var config = new AppConfig
            {
                Version = "1.0.0",
                ActiveProfileId = ActiveProfile?.Id ?? "default",
                Profiles = new ObservableCollection<Profile>(Profiles),
                Monitors = new ObservableCollection<MonitorInfo>(Monitors),
                KeyboardCaps = KeyboardCapabilities ?? new KeyboardCapabilities(),
                CaptureConfig = new CaptureConfig
                {
                    MonitorId = SelectedMonitor?.Id ?? 0,
                    TargetFps = CurrentCaptureFps
                }
            };

            var json = JsonSerializer.Serialize(config, new JsonSerializerOptions { WriteIndented = true });
            await File.WriteAllTextAsync(_configPath, json);
        }
        catch (Exception ex)
        {
            LastError = $"Failed to save configuration: {ex.Message}";
            ShowError = true;
        }
    }

    private void NavigateTo(NavigationPage? page)
    {
        if (page.HasValue)
            CurrentPage = page.Value;
    }

    private void ToggleAmbient()
    {
        IsAmbientEnabled = !IsAmbientEnabled;

        if (IsAmbientEnabled)
        {
            StartCapture();
            ApplyActiveProfile();
        }
        else
        {
            StopCapture();
            // Turn off keyboard lighting
            TestKeyboardColor(new ColorRGB(0, 0, 0));
        }
    }

    private void ApplyActiveProfile()
    {
        if (ActiveProfile == null) return;

        // Apply profile settings to native engine
        if (_nativeHandle != IntPtr.Zero)
        {
            NativeMethods.NitroLight_SetProfile(_nativeHandle, ActiveProfile);
        }

        CurrentModeText = ActiveProfile.Mode.ToString();
        CurrentBrightness = (byte)(ActiveProfile.Brightness * 255);
    }

    private void ApplyProfile(Profile? profile)
    {
        if (profile == null) return;

        ActiveProfile = profile;
        ApplyActiveProfile();
        SaveConfigurationAsync();
    }

    private void SaveProfile()
    {
        // This would open a dialog to create/edit profile
        // For now, just save current config
        SaveConfigurationAsync();
    }

    private void DeleteProfile(Profile? profile)
    {
        if (profile == null || profile.Id == "default") return;

        Profiles.Remove(profile);
        if (ActiveProfile == profile)
            ActiveProfile = Profiles.FirstOrDefault();

        SaveConfigurationAsync();
    }

    private void DuplicateProfile(Profile? profile)
    {
        if (profile == null) return;

        var clone = profile.Clone();
        Profiles.Add(clone);
        SaveConfigurationAsync();
    }

    private void RefreshMonitors()
    {
        if (_nativeHandle != IntPtr.Zero)
        {
            var monitors = NativeMethods.NitroLight_GetMonitors(_nativeHandle);
            _dispatcherQueue.TryEnqueue(() =>
            {
                Monitors.Clear();
                foreach (var m in monitors)
                    Monitors.Add(m);

                if (SelectedMonitor == null && Monitors.Count > 0)
                    SelectedMonitor = Monitors.First();
            });
        }
    }

    private async void RefreshMonitorsAsync()
    {
        await Task.Run(RefreshMonitors);
    }

    private void RefreshDevices()
    {
        if (_nativeHandle != IntPtr.Zero)
        {
            var caps = NativeMethods.NitroLight_GetKeyboardCapabilities(_nativeHandle);
            _dispatcherQueue.TryEnqueue(() =>
            {
                KeyboardCapabilities = caps;
                ConnectionStatus = caps != null ? "Connected" : "No Keyboard Found";
            });
        }
    }

    private async void RefreshDevicesAsync()
    {
        await Task.Run(RefreshDevices);
    }

    private void StartCapture()
    {
        if (_nativeHandle != IntPtr.Zero)
        {
            var config = new CaptureConfig
            {
                Backend = CaptureBackend.Auto,
                TargetFps = ActiveProfile?.CaptureFps ?? 30,
                MonitorId = SelectedMonitor?.Id ?? 0,
                MaxWidth = 1920,
                MaxHeight = 1080
            };

            NativeMethods.NitroLight_StartCapture(_nativeHandle, config);
            IsCapturing = true;
        }
        else if (IsSimulationMode)
        {
            IsCapturing = true;
            // Start simulation timer
            _simulationTimer?.Start();
        }
    }

    private void StopCapture()
    {
        if (_nativeHandle != IntPtr.Zero)
        {
            NativeMethods.NitroLight_StopCapture(_nativeHandle);
            IsCapturing = false;
        }
        else if (IsSimulationMode)
        {
            IsCapturing = false;
            _simulationTimer?.Stop();
        }
    }

    private void TestKeyboardColor(ColorRGB color)
    {
        if (_nativeHandle != IntPtr.Zero)
        {
            NativeMethods.NitroLight_SetKeyboardColor(_nativeHandle, color.R, color.G, color.B);
            PreviewColor = color;
        }
        else if (IsSimulationMode)
        {
            PreviewColor = color;
            // Update mock keyboard status
            if (KeyboardStatus != null)
            {
                KeyboardStatus.CurrentZoneColors.Clear();
                for (int i = 0; i < (KeyboardCapabilities?.ZoneCount ?? 4); i++)
                    KeyboardStatus.CurrentZoneColors.Add(color);
            }
        }
    }

    private void MinimizeToTray()
    {
        // Handled by App.xaml.cs
    }

    private void ExitApplication()
    {
        StopCapture();
        SaveConfigurationAsync();
        NativeMethods.NitroLight_Shutdown(_nativeHandle);
        Environment.Exit(0);
    }

    // Native callbacks
    private void OnFrameCaptured(IntPtr frameData, uint width, uint height, uint stride, ulong timestamp)
    {
        _dispatcherQueue.TryEnqueue(() =>
        {
            CurrentCaptureFps = (uint)(1000.0 / Math.Max(1, DateTime.Now.Subtract(_lastFrameTime).TotalMilliseconds));
            _lastFrameTime = DateTime.Now;

            if (CaptureStats != null)
            {
                CaptureStats.FramesCaptured++;
                CaptureStats.CurrentFps = CurrentCaptureFps;
                CaptureStats.LastFrameTimestamp = timestamp;
            }
        });
    }

    private void OnColorExtracted(byte r, byte g, byte b, float confidence, float sceneChangeScore)
    {
        _dispatcherQueue.TryEnqueue(() =>
        {
            var color = new ColorRGB(r, g, b);
            CurrentScreenColor = color;
            CurrentKeyboardColor = color;
            PreviewColor = color;

            if (ExtractedColors != null)
            {
                ExtractedColors.DominantColor = color;
                ExtractedColors.Confidence = confidence;
                ExtractedColors.SceneChangeScore = sceneChangeScore;
            }
        });
    }

    private void OnStatusUpdate(string status, int level)
    {
        _dispatcherQueue.TryEnqueue(() =>
        {
            ConnectionStatus = status;

            if (level == 0) // Error
            {
                LastError = status;
                ShowError = true;
            }
        });
    }

    private void OnError(string error, int hr)
    {
        _dispatcherQueue.TryEnqueue(() =>
        {
            LastError = $"Error 0x{hr:X}: {error}";
            ShowError = true;
        });
    }

    // Simulation timer for demo mode
    private DispatcherQueueTimer? _simulationTimer;
    private DateTime _lastFrameTime = DateTime.Now;
    private Random _random = new();
    private ColorRGB[] _demoColors = {
        new(255, 100, 50),   // Orange
        new(50, 200, 100),   // Green
        new(100, 150, 255),  // Blue
        new(255, 200, 50),   // Yellow
        new(200, 100, 255),  // Purple
        new(255, 80, 80),    // Red
        new(80, 255, 200),   // Cyan
        new(255, 255, 200)   // Warm white
    };
    private int _demoColorIndex = 0;

    private void StartUpdateTimer()
    {
        _simulationTimer = _dispatcherQueue.CreateTimer();
        _simulationTimer.Interval = TimeSpan.FromMilliseconds(100);
        _simulationTimer.Tick += (s, e) => UpdateSimulation();
        _simulationTimer.Start();
    }

    private void UpdateSimulation()
    {
        if (!IsSimulationMode) return;

        // Simulate color changes
        if (IsCapturing && IsAmbientEnabled)
        {
            // Slowly transition between demo colors
            var targetColor = _demoColors[_demoColorIndex];
            CurrentScreenColor = ColorRGB.LerpHsv(CurrentScreenColor, targetColor, 0.05f);
            CurrentKeyboardColor = CurrentScreenColor;
            PreviewColor = CurrentKeyboardColor;

            // Check if close to target
            var (h1, s1, v1) = CurrentScreenColor.ToHsv();
            var (h2, s2, v2) = targetColor.ToHsv();
            float dh = Math.Abs(h2 - h1);
            if (dh > 180) dh = 360 - dh;
            if (dh < 5 && Math.Abs(s2 - s1) < 0.05 && Math.Abs(v2 - v1) < 0.05)
            {
                _demoColorIndex = (_demoColorIndex + 1) % _demoColors.Length;
            }

            // Update FPS counters
            CurrentCaptureFps = 30;
            CurrentOutputFps = 60;
        }
    }
}

// P/Invoke declarations for native interop
internal static partial class NativeMethods
{
    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial IntPtr NitroLight_Initialize();

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_Shutdown(IntPtr handle);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetFrameCallback(IntPtr handle, FrameCallback callback);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetColorCallback(IntPtr handle, ColorCallback callback);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetStatusCallback(IntPtr handle, StatusCallback callback);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetErrorCallback(IntPtr handle, ErrorCallback callback);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_StartCapture(IntPtr handle, CaptureConfig config);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_StopCapture(IntPtr handle);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetProfile(IntPtr handle, Profile profile);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial void NitroLight_SetKeyboardColor(IntPtr handle, byte r, byte g, byte b);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial MonitorInfo[] NitroLight_GetMonitors(IntPtr handle);

    [System.Runtime.InteropServices.DllImport("NitroLight.Core.dll", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public static partial KeyboardCapabilities NitroLight_GetKeyboardCapabilities(IntPtr handle);

    // Callback delegates
    [System.Runtime.InteropServices.UnmanagedFunctionPointer(System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public delegate void FrameCallback(IntPtr frameData, uint width, uint height, uint stride, ulong timestamp);

    [System.Runtime.InteropServices.UnmanagedFunctionPointer(System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public delegate void ColorCallback(byte r, byte g, byte b, float confidence, float sceneChangeScore);

    [System.Runtime.InteropServices.UnmanagedFunctionPointer(System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public delegate void StatusCallback(string status, int level);

    [System.Runtime.InteropServices.UnmanagedFunctionPointer(System.Runtime.InteropServices.CallingConvention.Cdecl)]
    public delegate void ErrorCallback(string error, int hr);

    // Marshaling structs for P/Invoke
    [System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential)]
    public struct CaptureConfig
    {
        public int Backend;
        public uint TargetFps;
        public uint MaxWidth;
        public uint MaxHeight;
        public bool AllowHDR;
        public bool CaptureCursor;
        public bool PreferHardwareAcceleration;
        public uint MonitorId;
        public float DownscaleFactor;
    }

    [System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential, CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
    public struct MonitorInfo
    {
        public uint Id;
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string Name;
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string DeviceName;
        public int X;
        public int Y;
        public uint Width;
        public uint Height;
        public uint RefreshRate;
        public float DpiScale;
        public bool IsPrimary;
        public bool IsHDR;
    }

    [System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential, CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
    public struct KeyboardCapabilities
    {
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string DeviceId;
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string ModelName;
        public uint ZoneCount;
        public uint KeyCount;
        public bool SupportsPerKey;
        public bool SupportsMultiZone;
        public bool SupportsBrightness;
        public byte MinBrightness;
        public byte MaxBrightness;
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string HardwareBackend;
    }

    [System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential, CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
    public struct Profile
    {
        [System.Runtime.InteropServices.MarshalAs(System.Runtime.InteropServices.UnmanagedType.LPWStr)]
        public string Id;
        public int Mode;
        public int Algorithm;
        public uint MonitorId;
        public float Intensity;
        public float Brightness;
        public float Saturation;
        public float TransitionSpeed;
        public float Smoothing;
        public float DarkSuppression;
        public float HighlightSuppression;
        public float SceneChangeThreshold;
        public uint CaptureFps;
        public uint OutputFps;
        public byte StaticR;
        public byte StaticG;
        public byte StaticB;
    }
}