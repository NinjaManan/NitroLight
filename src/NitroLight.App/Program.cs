using Microsoft.UI.Dispatching;
using Microsoft.UI.Xaml;
using NitroLight.UI;
using System;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace NitroLight.App;

/// <summary>
/// Application entry point
/// </summary>
internal sealed class Program
{
    [STAThread]
    private static int Main(string[] args)
    {
        // Parse command line arguments
        bool startMinimized = false;
        bool debugMode = false;

        for (int i = 0; i < args.Length; i++)
        {
            switch (args[i].ToLowerInvariant())
            {
                case "--minimized":
                case "-m":
                    startMinimized = true;
                    break;
                case "--debug":
                case "-d":
                    debugMode = true;
                    break;
                case "--help":
                case "-h":
                    PrintHelp();
                    return 0;
            }
        }

        // Enable debug logging if requested
        if (debugMode)
        {
            Debug.Listeners.Add(new DefaultTraceListener());
            Debug.AutoFlush = true;
        }

        try
        {
            // Initialize WinUI
            var app = new App();

            if (startMinimized)
            {
                // Start minimized - the app will handle this in OnLaunched
                App.StartMinimized = true;
            }

            app.Run();
            return 0;
        }
        catch (Exception ex)
        {
            Debug.WriteLine($"Fatal error: {ex}");
            return -1;
        }
    }

    private static void PrintHelp()
    {
        Console.WriteLine("NitroLight - Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops");
        Console.WriteLine();
        Console.WriteLine("Usage: NitroLight [options]");
        Console.WriteLine();
        Console.WriteLine("Options:");
        Console.WriteLine("  -m, --minimized    Start minimized to system tray");
        Console.WriteLine("  -d, --debug        Enable debug logging");
        Console.WriteLine("  -h, --help         Show this help message");
    }
}

/// <summary>
/// Extended App class with startup options
/// </summary>
public sealed partial class App : Application
{
    public static bool StartMinimized { get; set; } = false;

    public App()
    {
        InitializeComponent();
        UnhandledException += App_UnhandledException;
    }

    protected override void OnLaunched(LaunchActivatedEventArgs args)
    {
        var viewModel = new MainViewModel
        {
            IsAmbientEnabled = !StartMinimized // Don't auto-enable if starting minimized
        };

        _mainWindow = new MainWindow
        {
            DataContext = viewModel
        };

        ConfigureWindow(_mainWindow);

        if (StartMinimized)
        {
            // Hide window initially
            var hWnd = WinRT.Interop.WindowNative.GetWindowHandle(_mainWindow);
            var windowId = Win32Interop.GetWindowIdFromWindow(hWnd);
            var appWindow = AppWindow.GetFromWindowId(windowId);
            var presenter = appWindow.Presenter as OverlappedPresenter;
            presenter?.SetBorderAndTitleBar(true, true);
            presenter.IsVisible = false;
        }
        else
        {
            _mainWindow.Activate();
        }

        InitializeTrayIcon();
    }

    private void App_UnhandledException(object sender, Microsoft.UI.Xaml.UnhandledExceptionEventArgs e)
    {
        Debug.WriteLine($"Unhandled exception: {e.Exception}");
        e.Handled = true;
    }
}