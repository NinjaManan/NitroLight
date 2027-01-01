using System;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using Newtonsoft.Json;

namespace NitroLight.CSharpHost
{
    // P/Invoke signatures for native libraries
    internal static class NativeMethods
    {
        // NitroLight.Core
        [DllImport("NitroLight.Core.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int RgbToHsv(int r, int g, int bVal, out double h, out double s, out double v);
        
        [DllImport("NitroLight.Core.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int HsvToRgb(double h, double s, double v, out int r, out int g, out int bVal);
        
        [DllImport("NitroLight.Core.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int RgbToLab(int r, int g, int b, out double l, out double a, out double bOut);

        // NitroLight.Capture
        [DllImport("NitroLight.Capture.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr CreateCaptureEngine(int backendType);
        
        [DllImport("NitroLight.Capture.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int CaptureFrame(IntPtr engine, int monitorIndex, IntPtr buffer, int bufferSize);
        
        [DllImport("NitroLight.Capture.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void DestroyCaptureEngine(IntPtr engine);
        
        [DllImport("NitroLight.Capture.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int GetMonitorCount();
        
        [DllImport("NitroLight.Capture.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int GetMonitorInfo(int index, out int width, out int height, out int refreshRate);

        // NitroLight.Color
        [DllImport("NitroLight.Color.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr CreateColorExtractor();
        
        [DllImport("NitroLight.Color.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int InitializeColorExtractor(IntPtr extractor, ref ExtractionConfig config);
        
        [DllImport("NitroLight.Color.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int ExtractColors(IntPtr extractor, IntPtr frameData, int width, int height, int stride, out ExtractedColors result);
        
        [DllImport("NitroLight.Color.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void DestroyColorExtractor(IntPtr extractor);

        // NitroLight.Keyboard
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr CreateKeyboardManager();
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int InitializeKeyboardManager(IntPtr manager);
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int AutoConnectKeyboardManager(IntPtr manager);
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void EnableSimulationMode(IntPtr manager, bool enable);
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int DetectKeyboards(IntPtr manager, out IntPtr devices, out int count);
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int SetAllZones(IntPtr manager, int r, int g, int b, int transitionMs);
        
        [DllImport("NitroLight.Keyboard.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void DestroyKeyboardManager(IntPtr manager);

        [StructLayout(LayoutKind.Sequential)]
        public struct ExtractionConfig
        {
            public int algorithm;
            public int downscaleWidth;
            public int downscaleHeight;
            public bool enableTemporalSmoothing;
            public float smoothingFactor;
            public float transitionSpeed;
            public float sceneChangeThreshold;
            public float saturationWeight;
            public float luminanceWeight;
            public bool useSpatialWeighting;
            public float spatialSigma;
            public float darkThreshold;
            public float highlightThreshold;
            public int kMeansClusters;
            public int kMeansIterations;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct ExtractedColors
        {
            public byte dominantR, dominantG, dominantB;
            public byte averageR, averageG, averageB;
            public byte weightedR, weightedG, weightedB;
            public float confidence;
            public float sceneChangeScore;
            public ulong timestamp;
            public uint frameNumber;
        }
    }

    class Program
    {
        static async Task Main(string[] args)
        {
            Console.WriteLine("==============================================================");
            Console.WriteLine("         NitroLight C# Host - Native Library Test");
            Console.WriteLine("==============================================================");

            try
            {
                // Test 1: Core color conversions
                Console.WriteLine("\n=== Testing NitroLight.Core ===");
                TestColorConversions();

                // Test 2: Keyboard
                Console.WriteLine("\n=== Testing NitroLight.Keyboard ===");
                await TestKeyboardAsync();

                // Test 3: Color extraction (if we have a frame)
                Console.WriteLine("\n=== Testing NitroLight.Color ===");
                TestColorExtraction();

                // Test 4: Capture (if available)
                Console.WriteLine("\n=== Testing NitroLight.Capture ===");
                TestCapture();

                Console.WriteLine("\n==============================================================");
                Console.WriteLine("All tests completed!");
            }
            catch (Exception ex)
            {
                Console.Error.WriteLine($"Error: {ex.Message}");
                Console.Error.WriteLine(ex.StackTrace);
            }

            Console.WriteLine("\nPress any key to exit...");
            Console.ReadKey();
        }

        static void TestColorConversions()
        {
            // Test RGB -> HSV
            int hr1 = NativeMethods.RgbToHsv(255, 0, 0, out double h, out double s, out double v);
            if (hr1 == 0)
            {
                Console.WriteLine($"RGB(255,0,0) -> HSV({h:F1}°, {s:P0}, {v:P0})");
            }
            else
            {
                Console.WriteLine($"RGB->HSV failed: 0x{hr1:X}");
            }

            // Test HSV -> RGB
            int hr2 = NativeMethods.HsvToRgb(120.0, 1.0, 1.0, out int r, out int g, out int bVal);
            if (hr2 == 0)
            {
                Console.WriteLine($"HSV(120,100%,100%) -> RGB({r},{g},{bVal})");
            }
            else
            {
                Console.WriteLine($"HSV->RGB failed: 0x{hr2:X}");
            }

            // Test RGB -> Lab
            int hr3 = NativeMethods.RgbToLab(255, 128, 0, out double l, out double a, out double bOut);
            if (hr3 == 0)
            {
                Console.WriteLine($"RGB(255,128,0) -> Lab(L={l:F1}, a={a:F1}, b={bOut:F1})");
            }
        }

        static async Task TestKeyboardAsync()
        {
            IntPtr manager = NativeMethods.CreateKeyboardManager();
            if (manager == IntPtr.Zero)
            {
                Console.WriteLine("Failed to create keyboard manager");
                return;
            }

            int hrInit = NativeMethods.InitializeKeyboardManager(manager);
            if (hrInit != 0)
            {
                Console.WriteLine($"Keyboard init failed: 0x{hrInit:X}");
                return;
            }

            // Enable simulation mode (no hardware needed)
            NativeMethods.EnableSimulationMode(manager, true);

            int hrAutoConnect = NativeMethods.AutoConnectKeyboardManager(manager);
            if (hrAutoConnect != 0)
            {
                Console.WriteLine($"AutoConnect failed (using simulation): 0x{hrAutoConnect:X}");
            }
            else
            {
                Console.WriteLine("Keyboard AutoConnect: OK");
            }

            // Test RGB colors
            var colors = new (byte r, byte g, byte b)[]
            {
                (255, 0, 0),    // Red
                (0, 255, 0),    // Green
                (0, 0, 255),    // Blue
                (255, 255, 255), // White
                (0, 0, 0)       // Off
            };

            foreach (var color in colors)
            {
                int hrSet = NativeMethods.SetAllZones(IntPtr.Zero, color.r, color.g, color.b, 0);
                Console.WriteLine($"  RGB({color.r},{color.g},{color.b}) -> {(hrSet == 0 ? "OK" : $"FAIL 0x{hrSet:X}")}");
                await Task.Delay(500);
            }

            // Cleanup
            NativeMethods.DestroyKeyboardManager(IntPtr.Zero);
        }

        static void TestColorExtraction()
        {
            Console.WriteLine("Color extractor test (requires valid frame data)...");
        }

        static void TestCapture()
        {
            Console.WriteLine("Capture test (requires monitor)...");
        }
    }
}
