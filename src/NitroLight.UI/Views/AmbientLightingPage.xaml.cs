using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using NitroLight.UI.Models;
using NitroLight.UI.ViewModels;
using System;
using Windows.UI;

namespace NitroLight.UI.Views;

/// <summary>
/// Ambient Lighting page code-behind
/// </summary>
public sealed partial class AmbientLightingPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public AmbientLightingPage()
    {
        InitializeComponent();
        Loaded += AmbientLightingPage_Loaded;
        DataContextChanged += AmbientLightingPage_DataContextChanged;
    }

    private void AmbientLightingPage_Loaded(object sender, RoutedEventArgs e)
    {
        UpdateModeDescription();
        UpdateLivePreviews();
    }

    private void AmbientLightingPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.CurrentScreenColor) ||
            e.PropertyName == nameof(ViewModel.CurrentKeyboardColor))
        {
            UpdateLivePreviews();
        }
        else if (e.PropertyName == nameof(ViewModel.ActiveProfile))
        {
            UpdateModeDescription();
        }
    }

    private void MasterToggle_Toggled(object sender, RoutedEventArgs e)
    {
        if (sender is ToggleSwitch toggle)
        {
            ViewModel.IsAmbientEnabled = toggle.IsOn;
        }
    }

    private void ModeComboBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        UpdateModeDescription();
        ViewModel.SaveConfigurationAsync();
    }

    private void UpdateModeDescription()
    {
        if (ViewModel?.ActiveProfile == null) return;

        string description = ViewModel.ActiveProfile.Mode switch
        {
            LightingMode.Off => "Keyboard lighting is completely disabled.",
            LightingMode.AmbientSync => "Keyboard follows dominant screen colors in real-time with balanced responsiveness.",
            LightingMode.AverageColor => "Keyboard shows the weighted average color of the entire screen.",
            LightingMode.DominantColor => "Keyboard displays the most prominent color detected on screen.",
            LightingMode.Cinematic => "Optimized for video content with strong temporal smoothing and slow transitions.",
            LightingMode.Gaming => "Prioritizes responsiveness with quick color transitions for gaming.",
            LightingMode.Static => "Displays a fixed, manually selected color.",
            LightingMode.Breathing => "Selected color pulses with a breathing animation.",
            LightingMode.Reactive => "Aggressively responds to significant screen content changes.",
            _ => ""
        };

        ModeDescription.Text = description;
    }

    private void RefreshMonitors_Click(object sender, RoutedEventArgs e)
    {
        ViewModel.RefreshMonitorsCommand.Execute(null);
    }

    private void UpdateLivePreviews()
    {
        if (ViewModel == null) return;

        if (LiveScreenBrush != null)
            LiveScreenBrush.Color = ViewModel.CurrentScreenColor.ToWindowsColor();
        if (LiveScreenHex != null)
            LiveScreenHex.Text = ViewModel.CurrentScreenColor.ToString();

        if (LiveKeyboardBrush != null)
            LiveKeyboardBrush.Color = ViewModel.CurrentKeyboardColor.ToWindowsColor();
        if (LiveKeyboardHex != null)
            LiveKeyboardHex.Text = ViewModel.CurrentKeyboardColor.ToString();
    }
}

/// <summary>
/// Converters
/// </summary>
public class BoolToVisibilityConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value is bool b && b ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class BoolToStringConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is bool b && parameter is string param)
        {
            var parts = param.Split(';');
            if (parts.Length >= 2)
                return b ? parts[0] : parts[1];
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}