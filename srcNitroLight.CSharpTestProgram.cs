using System;
using System.IO;
using System.Runtime.InteropServices;

namespace NitroLight.CSharpTest
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("╔════════════════════════════════════════════════════════════════════╗");
            Console.WriteLine("║                    NitroLight C# Test Application                   ║");
            Console.WriteLine("║         Real-time screen-to-keyboard RGB synchronization            ║");
            Console.WriteLine("╚════════════════════════════════════════════════════════════════════╝");
            Console.WriteLine();

            Console.WriteLine("Checking for native libraries...");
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
                Console.WriteLine($"  {(exists ? "✓" : "✗")} {lib,-25} - {desc}");
                allFound &= exists;
            }

            Console.WriteLine("└─────────────────────────────────────────────────────────────────────┘");
            Console.WriteLine();

            if (allFound)
            {
                Console.WriteLine("All native libraries found!");
                Console.WriteLine();
                Console.WriteLine("To use NitroLight from C#:");
                Console.WriteLine("1. Build the C++/CLI wrapper: src/NitroLight.CppCLI/NitroLight.CppCLI.vcxproj");
                Console.WriteLine("2. Reference NitroLightWrapper.dll in this C# project");
                Console.WriteLine("3. Use NitroLightWrapper namespace for all native functionality");
                Console.WriteLine();
                Console.WriteLine("Native library capabilities available:");
                Console.WriteLine("  • Screen capture: DXGI Desktop Duplication + WGC Graphics Capture");
                Console.WriteLine("  • Color extraction: K-means, histogram, dominant color, HSV/Lab");
                Console.WriteLine("  • Keyboard RGB: per-zone, per-key (simulation backend included)");
                Console.WriteLine("  • Color conversions: RGB ↔ HSV ↔ CIELAB");
                Console.WriteLine("  • Temporal smoothing with exponential moving averages");
                Console.WriteLine("  • Scene change detection");
                Console.WriteLine("  • Configuration management with JSON persistence");
            }
            else
            {
                Console.WriteLine("Some libraries missing - check build/native/lib/Debug/");
            }

            Console.WriteLine();
            Console.WriteLine("Build output: build/native/lib/Debug/");
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
        }
    }
}
