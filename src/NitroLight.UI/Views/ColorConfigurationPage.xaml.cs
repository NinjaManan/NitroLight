using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using NitroLight.UI.ViewModels;

namespace NitroLight.UI.Views;

/// <summary>
/// Color Configuration page code-behind
/// </summary>
public sealed partial class ColorConfigurationPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public ColorConfigurationPage()
    {
        InitializeComponent();
        Loaded += ColorConfigurationPage_Loaded;
        DataContextChanged += ColorConfigurationPage_DataContextChanged;
    }

    private void ColorConfigurationPage_Loaded(object sender, RoutedEventArgs e)
    {
        UpdateAlgorithmDescription();
    }

    private void ColorConfigurationPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.ActiveProfile))
        {
            UpdateAlgorithmDescription();
        }
    }

    private void AlgorithmComboBox_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        UpdateAlgorithmDescription();
        ViewModel.SaveConfigurationAsync();
    }

    private void UpdateAlgorithmDescription()
    {
        if (ViewModel?.ActiveProfile == null) return;

        string description = ViewModel.ActiveProfile.Algorithm switch
        {
            ColorAlgorithm.WeightedAverage => "Calculates a weighted average of all pixels, with weights based on saturation, luminance, and spatial position. Fast and stable.",
            ColorAlgorithm.HSVAnalysis => "Analyzes colors in HSV space using a 3D histogram. Better at finding dominant hues in colorful scenes.",
            ColorAlgorithm.LabAnalysis => "Uses CIELAB color space with K-means clustering for perceptually uniform color grouping. Most accurate but slower.",
            ColorAlgorithm.KMeansClustering => "Groups similar colors using K-means clustering in RGB space. Good for finding distinct color regions.",
            ColorAlgorithm.DominantColor => "Simple histogram-based dominant color detection in quantized RGB space. Very fast.",
            ColorAlgorithm.SaturationWeighted => "Heavily weights saturated pixels, ignoring grayscale content. Good for colorful content.",
            _ => ""
        };

        AlgorithmDescription.Text = description;
    }
}

/// <summary>
/// Converters
/// </summary>
public class FloatToStringConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is float f)
            return f.ToString("F2");
        return "0";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class BoolToVisibilityConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value is bool b && b ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class AlgorithmToVisibilityConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is ColorAlgorithm algo && parameter is string param)
        {
            return algo.ToString() == param ? Visibility.Visible : Visibility.Collapsed;
        }
        return Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}