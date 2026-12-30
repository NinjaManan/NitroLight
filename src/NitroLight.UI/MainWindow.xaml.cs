using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using NitroLight.UI.ViewModels;
using System;

namespace NitroLight.UI;

/// <summary>
/// Main application window
/// </summary>
public sealed partial class MainWindow : Window
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    public MainWindow()
    {
        InitializeComponent();
        Loaded += MainWindow_Loaded;
        Closed += MainWindow_Closed;
    }

    private void MainWindow_Loaded(object sender, RoutedEventArgs e)
    {
        // Navigate to dashboard initially
        NavigateTo(ViewModel.CurrentPage);
    }

    private void MainWindow_Closed(object sender, WindowEventArgs args)
    {
        // Cleanup
    }

    private void NavigationItem_Checked(object sender, RoutedEventArgs e)
    {
        if (sender is RadioButton rb && rb.Tag is string pageName)
        {
            if (Enum.TryParse<NavigationPage>(pageName, out var page))
            {
                NavigateTo(page);
                ViewModel.CurrentPage = page;
            }
        }
    }

    private void NavigateTo(NavigationPage page)
    {
        Type? pageType = page switch
        {
            NavigationPage.Dashboard => typeof(Views.DashboardPage),
            NavigationPage.AmbientLighting => typeof(Views.AmbientLightingPage),
            NavigationPage.ColorConfiguration => typeof(Views.ColorConfigurationPage),
            NavigationPage.Profiles => typeof(Views.ProfilesPage),
            NavigationPage.DeviceInfo => typeof(Views.DeviceInfoPage),
            NavigationPage.Settings => typeof(Views.SettingsPage),
            _ => typeof(Views.DashboardPage)
        };

        if (pageType != null)
        {
            ContentFrame.Navigate(pageType, ViewModel);

            // Update page title
            PageTitle.Text = page.ToString();
        }
    }

    private void AmbientToggle_Toggled(object sender, RoutedEventArgs e)
    {
        if (sender is ToggleSwitch toggle)
        {
            ViewModel.IsAmbientEnabled = toggle.IsOn;
        }
    }
}

/// <summary>
/// Converters
/// </summary>
public class BoolToBrushConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is bool b && parameter is string param)
        {
            var parts = param.Split(';');
            if (parts.Length >= 2)
            {
                var trueBrush = Application.Current.Resources[parts[0]] as Brush;
                var falseBrush = Application.Current.Resources[parts[1]] as Brush;
                return b ? trueBrush : falseBrush;
            }
        }
        return Application.Current.Resources["NitroTextMutedBrush"];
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

public class NullToVisibilityConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        return value != null ? Visibility.Visible : Visibility.Collapsed;
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}

public class ZoneCountToStringConverter : Microsoft.UI.Xaml.Data.IValueConverter
{
    public object Convert(object value, Type targetType, object parameter, string language)
    {
        if (value is uint count)
        {
            return count == 1 ? "Single Zone" : $"{count} Zones";
        }
        return "";
    }

    public object ConvertBack(object value, Type targetType, object parameter, string language)
        => throw new NotImplementedException();
}