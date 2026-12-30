using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using NitroLight.UI.ViewModels;
using System;
using System.Diagnostics;

namespace NitroLight.UI.Views;

/// <summary>
/// Settings page code-behind
/// </summary>
public sealed partial class SettingsPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public SettingsPage()
    {
        InitializeComponent();
        Loaded += SettingsPage_Loaded;
        DataContextChanged += SettingsPage_DataContextChanged;
    }

    private void SettingsPage_Loaded(object sender, RoutedEventArgs e)
    {
    }

    private void SettingsPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.AppConfig.EnableLogging))
        {
            // Log level visibility handled by binding
        }
    }

    private void StartWithWindows_Toggled(object sender, RoutedEventArgs e)
    {
        if (sender is ToggleSwitch toggle)
        {
            ViewModel.AppConfig.StartWithWindows = toggle.IsOn;
            SetStartupRegistry(toggle.IsOn);
            ViewModel.SaveConfigurationAsync();
        }
    }

    private void SetStartupRegistry(bool enable)
    {
        try
        {
            var keyPath = @"Software\Microsoft\Windows\CurrentVersion\Run";
            using var key = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(keyPath, true);
            if (key != null)
            {
                if (enable)
                {
                    var exePath = Process.GetCurrentProcess().MainModule?.FileName ?? "";
                    key.SetValue("NitroLight", $"\"{exePath}\" --minimized");
                }
                else
                {
                    key.DeleteValue("NitroLight", false);
                }
            }
        }
        catch (Exception ex)
        {
            System.Diagnostics.Debug.WriteLine($"Failed to set startup registry: {ex.Message}");
        }
    }

    private void DetectKeyboard_Click(object sender, RoutedEventArgs e)
    {
        ViewModel?.RefreshDevicesCommand.Execute(null);
    }

    private void ViewLicense_Click(object sender, RoutedEventArgs e)
    {
        // Open license file or URL
        Process.Start(new ProcessStartInfo("https://github.com/your-repo/NitroLight/blob/main/LICENSE") { UseShellExecute = true });
    }

    private void CheckUpdates_Click(object sender, RoutedEventArgs e)
    {
        // Check for updates
        Process.Start(new ProcessStartInfo("https://github.com/your-repo/NitroLight/releases") { UseShellExecute = true });
    }

    private void ReportIssue_Click(object sender, RoutedEventArgs e)
    {
        Process.Start(new ProcessStartInfo("https://github.com/your-repo/NitroLight/issues/new") { UseShellExecute = true });
    }

    private void ResetSettings_Click(object sender, RoutedEventArgs e)
    {
        // Show confirmation dialog
        var dialog = new ContentDialog
        {
            Title = "Reset All Settings",
            Content = "This will reset all profiles, settings, and configurations to defaults. This action cannot be undone.",
            PrimaryButtonText = "Reset",
            CloseButtonText = "Cancel",
            DefaultButton = ContentDialogButton.Close,
            XamlRoot = this.XamlRoot
        };

        var result = dialog.ShowAsync().AsTask().Result;
        if (result == ContentDialogResult.Primary)
        {
            ViewModel?.ResetToDefaults();
        }
    }

    private void ClearLogs_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            var logDir = System.IO.Path.Combine(localAppData, "NitroLight", "Logs");
            if (System.IO.Directory.Exists(logDir))
            {
                System.IO.Directory.Delete(logDir, true);
            }
        }
        catch (Exception ex)
        {
            System.Diagnostics.Debug.WriteLine($"Failed to clear logs: {ex.Message}");
        }
    }
}

