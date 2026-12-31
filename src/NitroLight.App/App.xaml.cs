using Microsoft.UI.Dispatching;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using NitroLight.UI.ViewModels;
using System;
using System.Runtime.InteropServices;
using Windows.Graphics;
using WinRT.Interop;

namespace NitroLight.UI;

/// <summary>
/// Main application class
/// </summary>
public sealed partial class App : Application
{
    private Window? _mainWindow;
    private MainViewModel? _viewModel;
    private OverlappedPresenter? _presenter;

    public App()
    {
        InitializeComponent();
        UnhandledException += App_UnhandledException;
    }

    protected override void OnLaunched(LaunchActivatedEventArgs args)
    {
        _viewModel = new MainViewModel();

        _mainWindow = new MainWindow
        {
            DataContext = _viewModel
        };

        // Configure window
        ConfigureWindow(_mainWindow);

        _mainWindow.Activate();

        // Initialize tray icon
        InitializeTrayIcon();
    }

    private void ConfigureWindow(Window window)
    {
        var hWnd = WindowNative.GetWindowHandle(window);
        var windowId = Win32Interop.GetWindowIdFromWindow(hWnd);
        var appWindow = AppWindow.GetFromWindowId(windowId);

        _presenter = appWindow.Presenter as OverlappedPresenter;
        if (_presenter != null)
        {
            _presenter.IsResizable = true;
            _presenter.IsMaximizable = true;
            _presenter.IsMinimizable = true;
            _presenter.SetBorderAndTitleBar(true, true);
        }

        // Set minimum size
        appWindow.Resize(new SizeInt32(900, 600));

        // Center on screen
        var displayArea = DisplayArea.GetFromWindowId(windowId, DisplayAreaFallback.Nearest);
        var centerX = (displayArea.WorkArea.Width - 900) / 2;
        var centerY = (displayArea.WorkArea.Height - 600) / 2;
        appWindow.Move(new PointInt32(centerX, centerY));

        // Set title
        window.Title = "NitroLight";
    }

    private void InitializeTrayIcon()
    {
        // System tray implementation would go here
        // Using Windows App SDK tray API or custom implementation
    }

    private void App_UnhandledException(object sender, Microsoft.UI.Xaml.UnhandledExceptionEventArgs e)
    {
        // Log exception
        System.Diagnostics.Debug.WriteLine($"Unhandled exception: {e.Exception}");
        e.Handled = true;
    }

    public static App Current => (App)Application.Current;

    public MainViewModel? ViewModel => _viewModel;

    public Window? MainWindow => _mainWindow;

    public void MinimizeToTray()
    {
        if (_mainWindow != null && _presenter != null)
        {
            _presenter.IsVisible = false;
        }
    }

    public void RestoreFromTray()
    {
        if (_mainWindow != null && _presenter != null)
        {
            _presenter.IsVisible = true;
            _mainWindow.Activate();
        }
    }

    public void ExitApplication()
    {
        _viewModel?.ExitApplication();
        _mainWindow?.Close();
    }
}