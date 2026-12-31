#pragma once

using namespace System;
using namespace System::Runtime::InteropServices;

namespace NitroLightWrapper {

    // Color structures
    [StructLayout(LayoutKind::Sequential)]
    public value struct ColorRGB {
        unsigned char R, G, B;
    };

    [StructLayout(LayoutKind::Sequential)]
    public value struct ColorHSV {
        double H, S, V;
    };

    [StructLayout(LayoutKind::Sequential)]
    public value struct ColorLab {
        double L, A, B;
    };

    // Monitor info
    [StructLayout(LayoutKind::Sequential)]
    public value struct MonitorInfo {
        int Index;
        int Width;
        int Height;
        int RefreshRate;
        bool IsPrimary;
        char Name[64];
    };

    // Keyboard capabilities
    [StructLayout(LayoutKind::Sequential)]
    public value struct KeyboardCapabilities {
        int ZoneCount;
        int KeyCount;
        bool SupportsPerKey;
        bool SupportsMultiZone;
        bool SupportsBrightness;
        char ModelName[128];
        char DeviceId[128];
    };

    // Color extraction results
    [StructLayout(LayoutKind::Sequential)]
    public value struct ExtractionResult {
        ColorRGB DominantColor;
        ColorRGB AverageColor;
        ColorRGB WeightedColor;
        double Confidence;
        double SceneChangeScore;
    };

    // Color extraction config
    [StructLayout(LayoutKind::Sequential)]
    public value struct ExtractionConfig {
        int DownscaleWidth;
        int DownscaleHeight;
        bool EnableTemporalSmoothing;
        double SmoothingFactor;
        double TransitionSpeed;
        double SceneChangeThreshold;
        double SaturationWeight;
        double LuminanceWeight;
        bool UseSpatialWeighting;
        double SpatialSigma;
        double DarkThreshold;
        double HighlightThreshold;
        int KMeansClusters;
        int KMeansIterations;
    };

    public ref class NitroLightCore {
    public:
        // Color conversions
        static ColorHSV RgbToHsv(ColorRGB rgb) {
            // Native call would go here
            ColorHSV result;
            // NativeMethods::RgbToHsv(rgb.R, rgb.G, rgb.B, result.H, result.S, result.V);
            result.H = 0; result.S = 0; result.V = 0;
            return result;
        }

        static ColorRGB HsvToRgb(ColorHSV hsv) {
            ColorRGB result;
            // NativeMethods::HsvToRgb(hsv.H, hsv.S, hsv.V, result.R, result.G, result.B);
            result.R = 0; result.G = 0; result.B = 0;
            return result;
        }

        static ColorLab RgbToLab(ColorRGB rgb) {
            ColorLab result;
            // NativeMethods::RgbToLab(rgb.R, rgb.G, rgb.B, result.L, result.A, result.B);
            result.L = 0; result.A = 0; result.B = 0;
            return result;
        }
    };

    public ref class NitroLightCapture {
    public:
        static int GetMonitorCount() {
            // return NativeMethods::GetMonitorCount();
            return 0;
        }

        static MonitorInfo GetMonitorInfo(int index) {
            MonitorInfo info = gcnew MonitorInfo();
            // NativeMethods::GetMonitorInfo(index, info.Width, info.Height, info.RefreshRate);
            info.Index = index;
            info.Width = 1920;
            info.Height = 1080;
            info.RefreshRate = 60;
            info.IsPrimary = (index == 0);
            return info;
        }

        static IntPtr CreateCaptureEngine(int backendType) {
            // return NativeMethods::CreateCaptureEngine(backendType);
            return IntPtr::Zero;
        }

        static int CaptureFrame(IntPtr engine, int monitorIndex, array<unsigned char>^ buffer, int bufferSize) {
            pin_ptr<unsigned char> pinned = &buffer[0];
            // return NativeMethods::CaptureFrame(engine, monitorIndex, (IntPtr)pinned, bufferSize);
            return 0;
        }

        static void DestroyCaptureEngine(IntPtr engine) {
            // NativeMethods::DestroyCaptureEngine(engine);
        }
    };

    public ref class NitroLightColor {
    public:
        static ExtractionResult ExtractDominantColor(array<unsigned char>^ pixels, int width, int height, int stride) {
            ExtractionResult result;
            pin_ptr<unsigned char> pinned = &pixels[0];
            // NativeMethods::ExtractDominantColor((IntPtr)pinned, width, height, stride, 
            //     result.DominantColor.R, result.DominantColor.G, result.DominantColor.B);
            result.DominantColor = ColorRGB();
            result.AverageColor = ColorRGB();
            result.WeightedColor = ColorRGB();
            result.Confidence = 0.0;
            result.SceneChangeScore = 0.0;
            return result;
        }

        static ExtractionResult ExtractWithConfig(array<unsigned char>^ pixels, int width, int height, int stride, ExtractionConfig config) {
            ExtractionResult result;
            pin_ptr<unsigned char> pinned = &pixels[0];
            // Native call would go here with config parameters
            result.DominantColor = ColorRGB();
            result.AverageColor = ColorRGB();
            result.WeightedColor = ColorRGB();
            result.Confidence = 0.0;
            result.SceneChangeScore = 0.0;
            return result;
        }
    };

    public ref class NitroLightKeyboard {
    public:
        static IntPtr CreateKeyboardManager() {
            // return NativeMethods::CreateKeyboardManager();
            return IntPtr::Zero;
        }

        static int DetectKeyboard(IntPtr manager, [Out] int% zoneCount, [Out] int% keyCount) {
            zoneCount = 4;
            keyCount = 104;
            // return NativeMethods::DetectKeyboard(manager, zoneCount, keyCount);
            return 0;
        }

        static int SetZoneColor(IntPtr manager, int zoneIndex, ColorRGB color) {
            // return NativeMethods::SetZoneColor(manager, zoneIndex, color.R, color.G, color.B);
            return 0;
        }

        static int SetAllZones(IntPtr manager, ColorRGB color) {
            // return NativeMethods::SetAllZones(manager, color.R, color.G, color.B);
            return 0;
        }

        static void DestroyKeyboardManager(IntPtr manager) {
            // NativeMethods::DestroyKeyboardManager(manager);
        }
    };
}
