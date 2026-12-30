using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Shapes;
using NitroLight.UI.Models;
using NitroLight.UI.ViewModels;
using System;
using System.Linq;
using Windows.UI;

namespace NitroLight.UI.Views;

/// <summary>
/// Dashboard page code-behind
/// </summary>
public sealed partial class DashboardPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public DashboardPage()
    {
        InitializeComponent();
        Loaded += DashboardPage_Loaded;
        DataContextChanged += DashboardPage_DataContextChanged;
    }

    private void DashboardPage_Loaded(object sender, RoutedEventArgs e)
    {
        InitializeKeyboardPreview();
        UpdateColorPreviews();
    }

    private void DashboardPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
            UpdateColorPreviews();
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.CurrentScreenColor) ||
            e.PropertyName == nameof(ViewModel.CurrentKeyboardColor) ||
            e.PropertyName == nameof(ViewModel.ExtractedColors))
        {
            UpdateColorPreviews();
        }
        else if (e.PropertyName == nameof(ViewModel.KeyboardCapabilities))
        {
            InitializeKeyboardPreview();
        }
    }

    private void InitializeKeyboardPreview()
    {
        if (ViewModel?.KeyboardCapabilities?.Zones == null) return;

        KeyboardPreviewGrid.Children.Clear();
        KeyboardPreviewGrid.ColumnDefinitions.Clear();
        KeyboardPreviewGrid.RowDefinitions.Clear();

        var zones = ViewModel.KeyboardCapabilities.Zones;
        int zoneCount = zones.Count;

        // Create grid layout based on zone count
        int columns = Math.Min(zoneCount, 4);
        int rows = (int)Math.Ceiling((double)zoneCount / columns);

        for (int c = 0; c < columns; c++)
            KeyboardPreviewGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        for (int r = 0; r < rows; r++)
            KeyboardPreviewGrid.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });

        // Add key rows (simplified keyboard layout)
        for (int r = 0; r < 5; r++)
            KeyboardPreviewGrid.RowDefinitions.Add(new RowDefinition { Height = new GridLength(30) });

        // Create zone rectangles
        for (int i = 0; i < zoneCount; i++)
        {
            int col = i % columns;
            int row = i / columns;

            var border = new Border
            {
                Style = (Style)Resources["NitroKeyboardZonePreview"],
                Margin = new Thickness(2),
                Child = new TextBlock
                {
                    Text = zones[i].Name,
                    Style = (Style)Resources["NitroTextBlockCaption"],
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    Foreground = new SolidColorBrush(Colors.White)
                }
            };

            Grid.SetColumn(border, col);
            Grid.SetRow(border, row);
            KeyboardPreviewGrid.Children.Add(border);

            // Store reference for updates
            border.Tag = zones[i];
        }

        // Add some key representations
        AddKeyRows();
    }

    private void AddKeyRows()
    {
        // Simplified key layout - just visual representation
        string[] keyRows = {
            "` 1 2 3 4 5 6 7 8 9 0 - =",
            "Tab Q W E R T Y U I O P [ ] \\",
            "Caps A S D F G H J K L ; ' Enter",
            "Shift Z X C V B N M , . / Shift",
            "Ctrl Win Alt Space Alt Fn Ctrl"
        };

        int startRow = KeyboardPreviewGrid.RowDefinitions.Count - 5;

        for (int r = 0; r < keyRows.Length; r++)
        {
            var keys = keyRows[r].Split(' ');
            var panel = new StackPanel
            {
                Orientation = Orientation.Horizontal,
                HorizontalAlignment = HorizontalAlignment.Center,
                Spacing = 2
            };

            foreach (var key in keys)
            {
                if (string.IsNullOrEmpty(key)) continue;

                var keyBorder = new Border
                {
                    Width = 28,
                    Height = 24,
                    Background = new SolidColorBrush(Color.FromArgb(255, 35, 35, 35)),
                    BorderBrush = new SolidColorBrush(Color.FromArgb(255, 60, 60, 60)),
                    BorderThickness = new Thickness(1),
                    CornerRadius = new CornerRadius(2),
                    Child = new TextBlock
                    {
                        Text = key,
                        FontSize = 8,
                        Foreground = new SolidColorBrush(Color.FromArgb(255, 180, 180, 180)),
                        HorizontalAlignment = HorizontalAlignment.Center,
                        VerticalAlignment = VerticalAlignment.Center
                    }
                };

                panel.Children.Add(keyBorder);
            }

            Grid.SetColumn(panel, 0);
            Grid.SetColumnSpan(panel, KeyboardPreviewGrid.ColumnDefinitions.Count);
            Grid.SetRow(panel, startRow + r);
            KeyboardPreviewGrid.Children.Add(panel);
        }
    }

    private void UpdateColorPreviews()
    {
        if (ViewModel == null) return;

        // Update screen color preview
        if (ScreenColorBrush != null)
            ScreenColorBrush.Color = ViewModel.CurrentScreenColor.ToWindowsColor();
        if (ScreenColorHex != null)
            ScreenColorHex.Text = ViewModel.CurrentScreenColor.ToString();

        // Update keyboard color preview
        if (KeyboardColorBrush != null)
            KeyboardColorBrush.Color = ViewModel.CurrentKeyboardColor.ToWindowsColor();
        if (KeyboardColorHex != null)
            KeyboardColorHex.Text = ViewModel.CurrentKeyboardColor.ToString();

        // Update extracted colors
        if (ViewModel.ExtractedColors != null)
        {
            if (DominantColorBrush != null)
                DominantColorBrush.Color = ViewModel.ExtractedColors.DominantColor.ToWindowsColor();
            if (DominantHex != null)
                DominantHex.Text = ViewModel.ExtractedColors.DominantColor.ToString();

            if (AverageColorBrush != null)
                AverageColorBrush.Color = ViewModel.ExtractedColors.AverageColor.ToWindowsColor();
            if (AverageHex != null)
                AverageHex.Text = ViewModel.ExtractedColors.AverageColor.ToString();

            if (WeightedColorBrush != null)
                WeightedColorBrush.Color = ViewModel.ExtractedColors.WeightedColor.ToWindowsColor();
            if (WeightedHex != null)
                WeightedHex.Text = ViewModel.ExtractedColors.WeightedColor.ToString();

            if (ConfidenceText != null)
                ConfidenceText.Text = $"{ViewModel.ExtractedColors.Confidence:P0}";
            if (ConfidenceColorBrush != null)
                ConfidenceColorBrush.Color = Color.FromArgb(255,
                    (byte)(ViewModel.ExtractedColors.Confidence * 255), 0, 0);

            if (SceneChangeText != null)
                SceneChangeText.Text = $"{ViewModel.ExtractedColors.SceneChangeScore:P0}";
            if (SceneChangeColorBrush != null)
            {
                byte val = (byte)(ViewModel.ExtractedColors.SceneChangeScore * 255);
                SceneChangeColorBrush.Color = Color.FromArgb(255, val, val, val);
            }
        }

        // Update keyboard zone previews
        if (ViewModel.KeyboardCapabilities?.Zones != null)
        {
            foreach (var child in KeyboardPreviewGrid.Children)
            {
                if (child is Border border && border.Tag is KeyboardZone zone)
                {
                    border.Background = new SolidColorBrush(zone.CurrentColor.ToWindowsColor());
                }
            }
        }

        // Update zone legend
        // The ItemsControl binds automatically
    }

    private void ChangeProfile_Click(object sender, RoutedEventArgs e)
    {
        ViewModel.NavigateCommand.Execute(NavigationPage.Profiles);
    }
}

/// <summary>
/// Converters
/// </summary>
public class ByteToPercentConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is byte b)
            return $"{(b / 255.0):P0}";
        return "0%";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class FloatToPercentConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is float f)
            return $"{f:P0}";
        return "0%";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class DoubleToMsConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is double d)
            return $"{d:F1} ms";
        return "0 ms";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ColorRGBToColorConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is ColorRGB rgb)
            return rgb.ToWindowsColor();
        return Colors.Black;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}