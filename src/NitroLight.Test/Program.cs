using System;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;

namespace NitroLight.Test
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("╔════════════════════════════════════════════════════════════════════╗");
            Console.WriteLine("║                    NitroLight Test Application                     ║");
            Console.WriteLine("║         Real-time screen-to-keyboard RGB synchronization           ║");
            Console.WriteLine("╚════════════════════════════════════════════════════════════════════╝");
            Console.WriteLine();

            Console.WriteLine("Native C++ Libraries Status:");
            Console.WriteLine("┌─────────────────────────────────────────────────────────────────────┐");
            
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
                allFound &= exists;
                Console.WriteLine($"  {(exists ? "✓" : "✗")} {lib,-25} - {desc}");
            }

            Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            Console.WriteLine();

            if (allFound)
            {
                Console.WriteLine("All native libraries found and ready!");
                Console.WriteLine();
                Console.WriteLine("Next steps to use NitroLight:");
                Console.WriteLine("1. Link these .lib files in a C++ application");
                Console.WriteLine("2. Or create DLLs from them for C# P/Invoke");
                Console.WriteLine("3. Or use C++/CLI wrapper for direct C# integration");
                Console.WriteLine();
                Console.WriteLine("The native backend provides:");
                Console.WriteLine("  • Screen capture via DXGI Desktop Duplication & WGC Graphics Capture");
                Console.WriteLine("  • Color extraction: K-means, histogram, weighted average, HSV/Lab");
                Console.WriteLine("  • Keyboard RGB control: per-zone, per-key (with simulation backend)");
                Console.WriteLine("  • Color space conversions: RGB ↔ HSV ↔ CIELAB");
                Console.WriteLine("  • Temporal smoothing with exponential moving averages");
                Console.WriteLine("  • Scene change detection");
                Console.WriteLine("  • Configuration management with JSON persistence");
            }
            else
            {
                Console.WriteLine("Some libraries missing - rebuild required");
            }

            Console.WriteLine();
            Console.WriteLine("Build output: build/native/lib/Debug/");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}
