using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using NitroLight.UI.Models;
using NitroLight.UI.ViewModels;
using System;
using System.Text;
using Windows.UI;

namespace NitroLight.UI.Views;

/// <summary>
/// Device Info page code-behind
/// </summary>
public sealed partial class DeviceInfoPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public DeviceInfoPage()
    {
        InitializeComponent();
        Loaded += DeviceInfoPage_Loaded;
        DataContextChanged += DeviceInfoPage_DataContextChanged;
    }

    private void DeviceInfoPage_Loaded(object sender, RoutedEventArgs e)
    {
        // Initialize with current diagnostics
        UpdateDiagnosticsText();
    }

    private void DeviceInfoPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.SystemInfo) ||
            e.PropertyName == nameof(ViewModel.KeyboardStatus) ||
            e.PropertyName == nameof(ViewModel.KeyboardCapabilities))
        {
            UpdateDiagnosticsText();
        }
    }

    private void RefreshSystemInfo_Click(object sender, RoutedEventArgs e)
    {
        // Trigger system info refresh via native
        if (ViewModel != null)
        {
            // This would call native method to refresh
        }
    }

    private void RefreshStatus_Click(object sender, RoutedEventArgs e)
    {
        ViewModel?.RefreshDevicesCommand.Execute(null);
    }

    private void TestAllZones_Click(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.KeyboardCapabilities?.Zones == null) return;

        var colors = new ColorRGB[]
        {
            new(255, 0, 0),    // Red
            new(0, 255, 0),    // Green
            new(0, 0, 255),    // Blue
            new(255, 255, 0),  // Yellow
            new(255, 0, 255),  // Magenta
            new(0, 255, 255),  // Cyan
            new(255, 128, 0),  // Orange
            new(128, 0, 255),  // Purple
        };

        for (int i = 0; i < ViewModel.KeyboardCapabilities.Zones.Count; i++)
        {
            var color = colors[i % colors.Length];
            ViewModel.TestKeyboardColorCommand.Execute(color);
        }
    }

    private void TestPerKey_Click(object sender, RoutedEventArgs e)
    {
        // Test per-key if supported
        if (!ViewModel.KeyboardCapabilities.SupportsPerKey) return;

        // Create rainbow gradient across keys
        int keyCount = (int)ViewModel.KeyboardCapabilities.KeyCount;
        var colors = new ColorRGB[keyCount];

        for (int i = 0; i < keyCount; i++)
        {
            float hue = (i / (float)keyCount) * 360f;
            colors[i] = ColorRGB.FromHsv(hue, 1.0f, 1.0f);
        }

        // Send to keyboard (would need native support)
    }

    private void CopyDiagnostics_Click(object sender, RoutedEventArgs e)
    {
        var diagnostics = ViewModel?.GetDiagnostics?.Invoke() ?? "";
        var dataPackage = new Windows.ApplicationModel.DataTransfer.DataPackage();
        dataPackage.SetText(diagnostics);
        Windows.ApplicationModel.DataTransfer.Clipboard.SetContent(dataPackage);
    }

    private void UpdateDiagnosticsText()
    {
        if (ViewModel?.SystemInfo == null) return;

        var sb = new StringBuilder();
        sb.AppendLine("=== NitroLight Diagnostics ===");
        sb.AppendLine($"Timestamp: {DateTime.Now:yyyy-MM-dd HH:mm:ss}");
        sb.AppendLine();

        sb.AppendLine("--- System ---");
        sb.AppendLine($"Laptop Model: {ViewModel.SystemInfo.LaptopModel}");
        sb.AppendLine($"CPU: {ViewModel.SystemInfo.CpuName}");
        sb.AppendLine($"GPU: {ViewModel.SystemInfo.GpuName}");
        sb.AppendLine($"Memory: {ViewModel.SystemInfo.MemoryInfo}");
        sb.AppendLine($"OS: {ViewModel.SystemInfo.OsVersion}");
        sb.AppendLine($"BIOS: {ViewModel.SystemInfo.BiosVersion}");
        sb.AppendLine();

        sb.AppendLine("--- Keyboard ---");
        sb.AppendLine($"Device ID: {ViewModel.KeyboardCapabilities?.DeviceId ?? "N/A"}");
        sb.AppendLine($"Model: {ViewModel.KeyboardCapabilities?.ModelName ?? "N/A"}");
        sb.AppendLine($"Backend: {ViewModel.SystemInfo?.ActiveBackend ?? "Unknown"}");
        sb.AppendLine($"Zones: {ViewModel.KeyboardCapabilities?.ZoneCount ?? 0}");
        sb.AppendLine($"Keys: {ViewModel.KeyboardCapabilities?.KeyCount ?? 0}");
        sb.AppendLine($"Per-Key: {ViewModel.KeyboardCapabilities?.SupportsPerKey ?? false}");
        sb.AppendLine($"Multi-Zone: {ViewModel.KeyboardCapabilities?.SupportsMultiZone ?? false}");
        sb.AppendLine($"Brightness: {ViewModel.KeyboardCapabilities?.SupportsBrightness ?? false}");
        sb.AppendLine();

        sb.AppendLine("--- Connection ---");
        sb.AppendLine($"Connected: {ViewModel.KeyboardStatus?.IsConnected ?? false}");
        sb.AppendLine($"Commands Sent: {ViewModel.KeyboardStatus?.CommandsSent ?? 0}");
        sb.AppendLine($"Succeeded: {ViewModel.KeyboardStatus?.CommandsSucceeded ?? 0}");
        sb.AppendLine($"Failed: {ViewModel.KeyboardStatus?.CommandsFailed ?? 0}");
        sb.AppendLine($"Last Error: {ViewModel.KeyboardStatus?.LastError ?? "None"}");
        sb.AppendLine();

        sb.AppendLine("--- Capture ---");
        sb.AppendLine($"Backend: {ViewModel.CaptureStats?.ActiveBackend ?? "Unknown"}");
        sb.AppendLine($"Capture FPS: {ViewModel.CurrentCaptureFps}");
        sb.AppendLine($"Output FPS: {ViewModel.CurrentOutputFps}");
        sb.AppendLine($"Avg Capture Latency: {ViewModel.CaptureStats?.AverageCaptureTimeMs:F1} ms");
        sb.AppendLine($"Avg Process Latency: {ViewModel.CaptureStats?.AverageProcessTimeMs:F1} ms");
        sb.AppendLine($"Frames Captured: {ViewModel.CaptureStats?.FramesCaptured ?? 0}");
        sb.AppendLine($"Frames Dropped: {ViewModel.CaptureStats?.FramesDropped ?? 0}");

        DiagnosticsText.Text = sb.ToString();
    }
}

