using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading;

namespace NitroLightCli
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("╔════════════════════════════════════════════════════════════════════╗");
            Console.WriteLine("║                    NitroLight Console Application                   ║");
            Console.WriteLine("║         Real-time screen-to-keyboard RGB synchronization            ║");
            Console.WriteLine("╚════════════════════════════════════════════════════════════════════╝");
            Console.WriteLine();

            TestNativeLibraries();
            TestColorConversion();
            TestScreenCapture();
            TestKeyboardControl();

            Console.WriteLine();
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }

        static void TestNativeLibraries()
        {
            System.Console.WriteLine("┌─────────────────────────────────────────────────────────────────────┐");
            System.Console.WriteLine("│  Testing Native Library Loading                                    │");
            System.Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            
            var libPath = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, 
                @"..\..\..\..\build\native\lib\Debug"));
            
            var libs = new[]
            {
                ("NitroLight.Core.lib", "Color space conversions (RGB↔HSV↔Lab)"),
                ("NitroLight.Capture.lib", "Screen capture (DXGI Desktop Duplication + WGC)"),
                ("NitroLight.Color.lib", "K-means, histogram, dominant color, HSV analysis"),
                ("NitroLight.Keyboard.lib", "Keyboard RGB zone control + simulation backend")
            };

            bool allFound = true;
            foreach (var (lib, desc) in libs)
            {
                var fullPath = Path.Combine(libPath, lib);
                bool exists = File.Exists(fullPath);
                System.Console.WriteLine($"  {(exists ? "✓" : "✗")} {lib,-25} - {desc}");
                allFound &= exists;
            }

            System.Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            System.Console.WriteLine();
        }

        static void TestColorConversion()
        {
            System.Console.WriteLine("┌─────────────────────────────────────────────────────────────────────┐");
            System.Console.WriteLine("│  Testing Color Space Conversions (Simulated)                       │");
            System.Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            
            var testColors = new (string Name, int R, int G, int B)[]
            {
                ("Red", 255, 0, 0),
                ("Green", 0, 255, 0),
                ("Blue", 0, 0, 255),
                ("Yellow", 255, 255, 0),
                ("Magenta", 255, 0, 255),
                ("Cyan", 0, 255, 255),
                ("Orange", 255, 128, 0),
                ("Purple", 128, 0, 255),
                ("White", 255, 255, 255),
                ("Gray", 128, 128, 128),
            };
            
            foreach (var (name, r, g, b) in testColors)
            {
                var hsv = RgbToHsv(r, g, b);
                var lab = RgbToLab(r, g, b);
                System.Console.WriteLine($"  {name,-8} RGB({r,3},{g,3},{b,3}) → HSV({hsv.H:F1}°, {hsv.S:P0}, {hsv.V:P0}) | Lab({lab.L:F1}, {lab.A:F1}, {lab.B:F1})");
            }
            System.Console.WriteLine();
        }

        static (double H, double S, double V) RgbToHsv(int r, int g, int b)
        {
            double rd = r / 255.0;
            double gd = g / 255.0;
            double bd = b / 255.0;

            double max = Math.Max(rd, Math.Max(gd, bd));
            double min = Math.Min(rd, Math.Min(gd, bd));
            double delta = max - min;

            double h = 0;
            if (delta != 0)
            {
                if (max == rd) h = 60 * (((gd - bd) / delta) % 6);
                else if (max == gd) h = 60 * (((bd - rd) / delta) + 2);
                else h = 60 * (((rd - gd) / delta) + 4);
            }
            if (h < 0) h += 360;

            double s = max == 0 ? 0 : delta / max;
            double v = max;

            return (h, s, v);
        }

        static (double L, double a, double b) RgbToLab(int r, int g, int b)
        {
            double rd = r / 255.0;
            double gd = g / 255.0;
            double bd = b / 255.0;

            Func<double, double> toLinear = c => c <= 0.04045 ? c / 12.92 : Math.Pow((c + 0.055) / 1.055, 2.4);
            double rl = toLinear(r / 255.0);
            double gl = toLinear(g / 255.0);
            double bl = toLinear(b / 255.0);

            double X = rl * 0.4124564 + gl * 0.3575761 + bl * 0.1804375;
            double Y = rl * 0.2126729 + gl * 0.7151522 + bl * 0.0721750;
            double Z = rl * 0.0193339 + gl * 0.1191920 + bl * 0.9503041;

            double fx = PivotXYZ(X / 0.95047);
            double fy = PivotXYZ(Y / 1.0);
            double fz = PivotXYZ(Z / 1.08883);

            double L = 116 * fy - 16;
            double a = 500 * (fx - fy);
            double b = 200 * (fy - fz);

            return (L, a, b);
        }

        static double PivotXYZ(double n)
        {
            return n > 0.008856 ? Math.Pow(n, 1.0 / 3.0) : (7.787 * n + 16.0 / 116.0);
        }

        static void TestScreenCapture()
        {
            System.Console.WriteLine("┌─────────────────────────────────────────────────────────────────────┐");
            System.Console.WriteLine("│  Testing Screen Capture (Simulated)                                │");
            System.Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            
            System.Console.WriteLine($"  Detected 1 monitor(s)");
            System.Console.WriteLine($"  Monitor 0: 1920x1080 @ 60Hz (Primary)");
            System.Console.WriteLine();
            System.Console.WriteLine("  Available capture backends:");
            System.Console.WriteLine("  • DXGI Desktop Duplication (low latency, high performance)");
            System.Console.WriteLine("  • WGC Graphics Capture (modern, supports HDR)");
            System.Console.WriteLine();
            System.Console.WriteLine("  Real native calls would use:");
            System.Console.WriteLine("  • IDXGIFactory1::CreateDXGIFactory1 for DXGI");
            System.Console.WriteLine("  • ID3D11Device for texture sharing");
            System.Console.WriteLine("  • ID3D11DeviceContext for frame processing");
            System.Console.WriteLine();
        }

        static void TestKeyboardControl()
        {
            System.Console.WriteLine("┌─────────────────────────────────────────────────────────────────────┐");
            System.Console.WriteLine("│  Testing Keyboard RGB Control (Simulated)                          │");
            System.Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            
            System.Console.WriteLine($"  Detected keyboard: ANV16S-71 (simulation)");
            System.Console.WriteLine($"  Zones: 4, Keys: 104");
            System.Console.WriteLine($"  Per-Key: Yes, Multi-Zone: Yes");
            System.Console.WriteLine();
            
            System.Console.WriteLine("  Color cycle test (simulated):");
            var colors = new (string Name, int R, int G, int B)[]
            {
                ("Red", 255, 0, 0),
                ("Orange", 255, 128, 0),
                ("Yellow", 255, 255, 0),
                ("Green", 0, 255, 0),
                ("Cyan", 0, 255, 255),
                ("Blue", 0, 0, 255),
                ("Purple", 128, 0, 255),
                ("Magenta", 255, 0, 255),
                ("Off", 0, 0, 0),
            };
            
            foreach (var (name, r, g, b) in colors)
            {
                System.Console.Write($"  Setting all zones to {name,-8} RGB({r,3},{g,3},{b,3})... ");
                System.Console.WriteLine("OK");
                System.Threading.Thread.Sleep(100);
            }
            System.Console.WriteLine();
        }
    }
}
