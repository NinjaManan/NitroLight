namespace NitroLight.UI.Models;

using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;
using CommunityToolkit.Mvvm.ComponentModel;

/// <summary>
/// Lighting mode enumeration
/// </summary>
public enum LightingMode
{
    Off = 0,
    AmbientSync = 1,
    AverageColor = 2,
    DominantColor = 3,
    Cinematic = 4,
    Gaming = 5,
    Static = 6,
    Breathing = 7,
    Reactive = 8
}

/// <summary>
/// Color extraction algorithm
/// </summary>
public enum ColorAlgorithm
{
    WeightedAverage = 0,
    HSVAnalysis = 1,
    LabAnalysis = 2,
    KMeansClustering = 3,
    DominantColor = 4,
    SaturationWeighted = 5
}

/// <summary>
/// Monitor information
/// </summary>
public partial class MonitorInfo : ObservableObject
{
    [ObservableProperty] private uint _id;
    [ObservableProperty] private string _name = "";
    [ObservableProperty] private string _deviceName = "";
    [ObservableProperty] private int _x;
    [ObservableProperty] private int _y;
    [ObservableProperty] private uint _width;
    [ObservableProperty] private uint _height;
    [ObservableProperty] private uint _refreshRate = 60;
    [ObservableProperty] private float _dpiScale = 1.0f;
    [ObservableProperty] private bool _isPrimary;
    [ObservableProperty] private bool _isHDR;

    public string DisplayName => $"{Name} ({Width}x{Height}@{RefreshRate}Hz)";
    public string Resolution => $"{Width}x{Height}";
}

/// <summary>
/// Keyboard zone information
/// </summary>
public partial class KeyboardZone : ObservableObject
{
    [ObservableProperty] private uint _index;
    [ObservableProperty] private string _name = "";
    [ObservableProperty] private uint _keyCount;
    [ObservableProperty] private ColorRGB _currentColor;
    [ObservableProperty] private ColorRGB _targetColor;
    [ObservableProperty] private bool _isControllable = true;
}

/// <summary>
/// Keyboard capabilities
/// </summary>
public partial class KeyboardCapabilities : ObservableObject
{
    [ObservableProperty] private string _deviceId = "";
    [ObservableProperty] private string _modelName = "";
    [ObservableProperty] private uint _zoneCount = 1;
    [ObservableProperty] private uint _keyCount;
    [ObservableProperty] private bool _supportsPerKey;
    [ObservableProperty] private bool _supportsMultiZone;
    [ObservableProperty] private bool _supportsBrightness = true;
    [ObservableProperty] private byte _minBrightness;
    [ObservableProperty] private byte _maxBrightness = 255;
    [ObservableProperty] private ObservableCollection<KeyboardZone> _zones = new();
    [ObservableProperty] private string _hardwareBackend = "";
    [ObservableProperty] private ObservableCollection<byte> _supportedModes = new();
    [ObservableProperty] private uint _maxTransitionMs;
    [ObservableProperty] private bool _supportsPersistentStorage;
    [ObservableProperty] private string _firmwareVersion = "";
    [ObservableProperty] private string _hardwareRevision = "";
}

/// <summary>
/// Keyboard status
/// </summary>
public partial class KeyboardStatus : ObservableObject
{
    [ObservableProperty] private bool _isConnected;
    [ObservableProperty] private bool _isBusy;
    [ObservableProperty] private byte _currentBrightness = 255;
    [ObservableProperty] private byte _currentMode;
    [ObservableProperty] private ObservableCollection<ColorRGB> _currentZoneColors = new();
    [ObservableProperty] private string _lastError = "";
    [ObservableProperty] private DateTime _lastUpdate = DateTime.Now;
    [ObservableProperty] private ulong _commandsSent;
    [ObservableProperty] private ulong _commandsSucceeded;
    [ObservableProperty] private ulong _commandsFailed;
}

/// <summary>
/// Lighting profile
/// </summary>
public partial class Profile : ObservableObject
{
    [ObservableProperty] private string _id = "";
    [ObservableProperty] private string _name = "";
    [ObservableProperty] private string _description = "";
    [ObservableProperty] private LightingMode _mode = LightingMode.AmbientSync;
    [ObservableProperty] private ColorAlgorithm _algorithm = ColorAlgorithm.DominantColor;
    [ObservableProperty] private uint _monitorId;
    [ObservableProperty] private float _intensity = 1.0f;
    [ObservableProperty] private float _brightness = 1.0f;
    [ObservableProperty] private float _saturation = 1.0f;
    [ObservableProperty] private float _transitionSpeed = 0.5f;
    [ObservableProperty] private float _smoothing = 0.7f;
    [ObservableProperty] private float _darkSuppression = 0.1f;
    [ObservableProperty] private float _highlightSuppression = 0.9f;
    [ObservableProperty] private float _sceneChangeThreshold = 0.3f;
    [ObservableProperty] private uint _captureFps = 30;
    [ObservableProperty] private uint _outputFps = 60;
    [ObservableProperty] private ColorRGB _staticColor = new(255, 0, 0);
    [ObservableProperty] private bool _enabled = true;
    [ObservableProperty] private DateTime _created = DateTime.Now;
    [ObservableProperty] private DateTime _modified = DateTime.Now;

    public Profile() { }

    public Profile(string id, string name)
    {
        Id = id;
        Name = name;
        Created = DateTime.Now;
        Modified = DateTime.Now;
    }

    public Profile Clone()
    {
        return new Profile
        {
            Id = Guid.NewGuid().ToString(),
            Name = Name + " (Copy)",
            Description = Description,
            Mode = Mode,
            Algorithm = Algorithm,
            MonitorId = MonitorId,
            Intensity = Intensity,
            Brightness = Brightness,
            Saturation = Saturation,
            TransitionSpeed = TransitionSpeed,
            Smoothing = Smoothing,
            DarkSuppression = DarkSuppression,
            HighlightSuppression = HighlightSuppression,
            SceneChangeThreshold = SceneChangeThreshold,
            CaptureFps = CaptureFps,
            OutputFps = OutputFps,
            StaticColor = StaticColor,
            Enabled = Enabled,
            Created = DateTime.Now,
            Modified = DateTime.Now
        };
    }
}

/// <summary>
/// Application configuration
/// </summary>
public partial class AppConfig : ObservableObject
{
    [ObservableProperty] private string _version = "1.0.0";
    [ObservableProperty] private string _activeProfileId = "default";
    [ObservableProperty] private bool _startMinimized;
    [ObservableProperty] private bool _startWithWindows;
    [ObservableProperty] private bool _minimizeToTray = true;
    [ObservableProperty] private bool _enableLogging = true;
    [ObservableProperty] private int _logLevel = 2;
    [ObservableProperty] private uint _globalCaptureFps = 30;
    [ObservableProperty] private uint _globalOutputFps = 60;
    [ObservableProperty] private ObservableCollection<Profile> _profiles = new();
    [ObservableProperty] private ObservableCollection<MonitorInfo> _monitors = new();
    [ObservableProperty] private KeyboardCapabilities _keyboardCaps = new();
    [ObservableProperty] private CaptureConfig _captureConfig = new();
}

/// <summary>
/// Capture configuration
/// </summary>
public partial class CaptureConfig : ObservableObject
{
    [ObservableProperty] private CaptureBackend _backend = CaptureBackend.Auto;
    [ObservableProperty] private uint _targetFps = 30;
    [ObservableProperty] private uint _maxWidth = 1920;
    [ObservableProperty] private uint _maxHeight = 1080;
    [ObservableProperty] private bool _allowHDR = true;
    [ObservableProperty] private bool _captureCursor = false;
    [ObservableProperty] private bool _preferHardwareAcceleration = true;
    [ObservableProperty] private uint _monitorId;
    [ObservableProperty] private float _downscaleFactor = 1.0f;
}

/// <summary>
/// Capture backend
/// </summary>
public enum CaptureBackend
{
    Auto = 0,
    GraphicsCapture = 1,
    DesktopDuplication = 2,
    BitBlt = 3
}

/// <summary>
/// Capture statistics
/// </summary>
public partial class CaptureStats : ObservableObject
{
    [ObservableProperty] private ulong _framesCaptured;
    [ObservableProperty] private ulong _framesDropped;
    [ObservableProperty] private ulong _framesProcessed;
    [ObservableProperty] private double _averageCaptureTimeMs;
    [ObservableProperty] private double _averageProcessTimeMs;
    [ObservableProperty] private double _currentFps;
    [ObservableProperty] private ulong _lastFrameTimestamp;
    [ObservableProperty] private int _currentQueueSize;
    [ObservableProperty] private CaptureBackend _activeBackend;
    [ObservableProperty] private string _lastError = "";
}

/// <summary>
/// Extracted colors result
/// </summary>
public partial class ExtractedColors : ObservableObject
{
    [ObservableProperty] private ColorRGB _dominantColor;
    [ObservableProperty] private ColorRGB _averageColor;
    [ObservableProperty] private ColorRGB _weightedColor;
    [ObservableProperty] private ObservableCollection<ColorCluster> _colorClusters = new();
    [ObservableProperty] private float _confidence;
    [ObservableProperty] private float _sceneChangeScore;
    [ObservableProperty] private ulong _timestamp;
    [ObservableProperty] private uint _frameNumber;
}

/// <summary>
/// Color cluster for K-means results
/// </summary>
public partial class ColorCluster : ObservableObject
{
    [ObservableProperty] private ColorRGB _color;
    [ObservableProperty] private float _weight;
    [ObservableProperty] private int _count;
}

/// <summary>
/// Spatial color grid for multi-zone keyboards
/// </summary>
public partial class SpatialColorGrid : ObservableObject
{
    [ObservableProperty] private uint _gridWidth = 4;
    [ObservableProperty] private uint _gridHeight = 2;
    [ObservableProperty] private ObservableCollection<ObservableCollection<ColorRGB>> _colors = new();
    [ObservableProperty] private ObservableCollection<ObservableCollection<float>> _weights = new();

    public SpatialColorGrid(uint width = 4, uint height = 2)
    {
        GridWidth = width;
        GridHeight = height;
        InitializeGrid();
    }

    private void InitializeGrid()
    {
        Colors.Clear();
        Weights.Clear();

        for (uint y = 0; y < GridHeight; y++)
        {
            var colorRow = new ObservableCollection<ColorRGB>();
            var weightRow = new ObservableCollection<float>();
            for (uint x = 0; x < GridWidth; x++)
            {
                colorRow.Add(new ColorRGB(0, 0, 0));
                weightRow.Add(0f);
            }
            Colors.Add(colorRow);
            Weights.Add(weightRow);
        }
    }

    public ColorRGB GetColor(uint x, uint y)
    {
        if (y < Colors.Count && x < Colors[(int)y].Count)
            return Colors[(int)y][(int)x];
        return new ColorRGB(0, 0, 0);
    }

    public void SetColor(uint x, uint y, ColorRGB color)
    {
        if (y < Colors.Count && x < Colors[(int)y].Count)
            Colors[(int)y][(int)x] = color;
    }

    public float GetWeight(uint x, uint y)
    {
        if (y < Weights.Count && x < Weights[(int)y].Count)
            return Weights[(int)y][(int)x];
        return 0f;
    }

    public void SetWeight(uint x, uint y, float weight)
    {
        if (y < Weights.Count && x < Weights[(int)y].Count)
            Weights[(int)y][(int)x] = weight;
    }
}

/// <summary>
/// Hardware backend type
/// </summary>
public enum HardwareBackend
{
    Unknown = 0,
    AcerEC = 1,
    AcerWMI = 2,
    AcerHID = 3,
    GenericHID = 4,
    OpenRGB = 5,
    RazerChroma = 6,
    LogitechGHub = 7,
    CorsairiCUE = 8,
    Simulation = 99
}

/// <summary>
/// Keyboard device info
/// </summary>
public partial class KeyboardDevice : ObservableObject
{
    [ObservableProperty] private string _devicePath = "";
    [ObservableProperty] private string _hardwareId = "";
    [ObservableProperty] private string _friendlyName = "";
    [ObservableProperty] private string _manufacturer = "";
    [ObservableProperty] private string _model = "";
    [ObservableProperty] private HardwareBackend _backend = HardwareBackend.Unknown;
    [ObservableProperty] private ushort _vendorId;
    [ObservableProperty] private ushort _productId;
    [ObservableProperty] private ushort _version;
    [ObservableProperty] private bool _isConnected;
}

/// <summary>
/// System info for diagnostics
/// </summary>
public partial class SystemInfo : ObservableObject
{
    [ObservableProperty] private string _laptopModel = "";
    [ObservableProperty] private string _cpuName = "";
    [ObservableProperty] private string _gpuName = "";
    [ObservableProperty] private string _memoryInfo = "";
    [ObservableProperty] private string _osVersion = "";
    [ObservableProperty] private string _biosVersion = "";
    [ObservableProperty] private KeyboardCapabilities _keyboardCaps = new();
    [ObservableProperty] private HardwareBackend _activeBackend = HardwareBackend.Unknown;
    [ObservableProperty] private string _lastRgbCommand = "";
    [ObservableProperty] private int _communicationErrors;
    [ObservableProperty] private DateTime _lastSuccessfulCommand = DateTime.MinValue;
}