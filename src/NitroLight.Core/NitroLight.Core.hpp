#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <optional>
#include <variant>
#include <algorithm>

namespace NitroLight::Core {

// Forward declarations
struct ColorRGB;
struct ColorHSV;
struct ColorLab;
struct MonitorInfo;
struct CaptureFrame;
struct KeyboardZone;
struct KeyboardCapabilities;
struct Profile;
struct AppConfig;
struct SpatialColorGrid;

// Version information
constexpr uint32_t VERSION_MAJOR = 1;
constexpr uint32_t VERSION_MINOR = 0;
constexpr uint32_t VERSION_PATCH = 0;
constexpr const char* VERSION_STRING = "1.0.0";

inline std::string GetVersionString() {
    return VERSION_STRING;
}

// Color representations
struct ColorRGB {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    constexpr ColorRGB() = default;
    constexpr ColorRGB(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}

    bool operator==(const ColorRGB& other) const noexcept {
        return r == other.r && g == other.g && b == other.b;
    }
    bool operator!=(const ColorRGB& other) const noexcept {
        return !(*this == other);
    }

    static ColorRGB FromFloat(float r, float g, float b) noexcept {
        auto clamp_byte = [](float v) -> uint8_t {
            if (v <= 0.0f) return 0;
            if (v >= 255.0f) return 255;
            return static_cast<uint8_t>(v);
        };
        return ColorRGB{
            clamp_byte(r * 255.0f),
            clamp_byte(g * 255.0f),
            clamp_byte(b * 255.0f)
        };
    }

    static ColorRGB Lerp(const ColorRGB& a, const ColorRGB& b, float t) noexcept {
        if (t <= 0.0f) return a;
        if (t >= 1.0f) return b;
        return ColorRGB{
            static_cast<uint8_t>(a.r + (b.r - a.r) * t),
            static_cast<uint8_t>(a.g + (b.g - a.g) * t),
            static_cast<uint8_t>(a.b + (b.b - a.b) * t)
        };
    }
};

struct ColorHSV {
    float h = 0.0f;  // 0-360
    float s = 0.0f;  // 0-1
    float v = 0.0f;  // 0-1

    constexpr ColorHSV() = default;
    constexpr ColorHSV(float h_, float s_, float v_) : h(h_), s(s_), v(v_) {}

    static ColorHSV FromRGB(const ColorRGB& rgb) noexcept;
    ColorRGB ToRGB() const noexcept;
};

struct ColorLab {
    float l = 0.0f;  // 0-100
    float a = 0.0f;  // -128 to 127
    float b = 0.0f;  // -128 to 127

    constexpr ColorLab() = default;
    constexpr ColorLab(float l_, float a_, float b_) : l(l_), a(a_), b(b_) {}

    static ColorLab FromRGB(const ColorRGB& rgb) noexcept;
    ColorRGB ToRGB() const noexcept;
};

// Monitor information
struct MonitorInfo {
    uint32_t id = 0;
    std::wstring name;
    std::wstring deviceName;
    int32_t x = 0;
    int32_t y = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t refreshRate = 60;
    float dpiScale = 1.0f;
    bool isPrimary = false;
    bool isHDR = false;
};

// Captured frame data
struct CaptureFrame {
    std::vector<uint8_t> data;  // BGRA format
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t stride = 0;
    uint64_t timestamp = 0;  // QPC ticks
    uint32_t frameNumber = 0;
    MonitorInfo monitor;

    CaptureFrame() = default;
    CaptureFrame(uint32_t w, uint32_t h) : width(w), height(h), stride(w * 4), data(w * h * 4) {}

    bool IsValid() const noexcept { return !data.empty() && width > 0 && height > 0; }
    size_t GetSizeBytes() const noexcept { return data.size(); }
    const uint8_t* GetScanline(uint32_t y) const noexcept { return data.data() + y * stride; }
    uint8_t* GetScanline(uint32_t y) noexcept { return data.data() + y * stride; }
};

// Keyboard lighting zone
struct KeyboardZone {
    uint32_t index = 0;
    std::string name;
    uint32_t keyCount = 0;
    std::vector<uint32_t> keyIndices;  // Indices of keys in this zone
    ColorRGB currentColor;
    ColorRGB targetColor;
    bool isControllable = true;
};

// Keyboard capabilities
struct KeyboardCapabilities {
    std::string deviceId;
    std::string modelName;
    uint32_t zoneCount = 1;
    uint32_t keyCount = 0;
    bool supportsPerKey = false;
    bool supportsMultiZone = false;
    bool supportsBrightness = true;
    uint8_t minBrightness = 0;
    uint8_t maxBrightness = 255;
    std::vector<KeyboardZone> zones;
    std::string hardwareBackend;  // "AcerEC", "WMI", "HID", etc.
};

// Spatial color grid (for multi-zone keyboards)
struct SpatialColorGrid {
    uint32_t gridWidth = 4;
    uint32_t gridHeight = 2;
    std::vector<ColorRGB> colors; // gridWidth * gridHeight colors
    std::vector<float> weights;   // Confidence weights for each cell

    SpatialColorGrid(uint32_t w = 4, uint32_t h = 2) : gridWidth(w), gridHeight(h) {
        colors.resize(w * h, {0, 0, 0});
        weights.resize(w * h, 0.0f);
    }

    ColorRGB& At(uint32_t x, uint32_t y) {
        return colors[y * gridWidth + x];
    }

    const ColorRGB& At(uint32_t x, uint32_t y) const {
        return colors[y * gridWidth + x];
    }

    float& Weight(uint32_t x, uint32_t y) {
        return weights[y * gridWidth + x];
    }

    float Weight(uint32_t x, uint32_t y) const {
        return weights[y * gridWidth + x];
    }
};

// Lighting modes
enum class LightingMode : uint8_t {
    Off = 0,
    AmbientSync = 1,
    AverageColor = 2,
    DominantColor = 3,
    Cinematic = 4,
    Gaming = 5,
    Static = 6,
    Breathing = 7,
    Reactive = 8
};

inline const char* LightingModeToString(LightingMode mode) {
    switch (mode) {
        case LightingMode::Off: return "Off";
        case LightingMode::AmbientSync: return "Ambient Sync";
        case LightingMode::AverageColor: return "Average Color";
        case LightingMode::DominantColor: return "Dominant Color";
        case LightingMode::Cinematic: return "Cinematic";
        case LightingMode::Gaming: return "Gaming";
        case LightingMode::Static: return "Static";
        case LightingMode::Breathing: return "Breathing";
        case LightingMode::Reactive: return "Reactive";
    }
    return "Unknown";
}

inline LightingMode LightingModeFromString(const std::string& str) {
    if (str == "Off") return LightingMode::Off;
    if (str == "AmbientSync") return LightingMode::AmbientSync;
    if (str == "AverageColor") return LightingMode::AverageColor;
    if (str == "DominantColor") return LightingMode::DominantColor;
    if (str == "Cinematic") return LightingMode::Cinematic;
    if (str == "Gaming") return LightingMode::Gaming;
    if (str == "Static") return LightingMode::Static;
    if (str == "Breathing") return LightingMode::Breathing;
    if (str == "Reactive") return LightingMode::Reactive;
    return LightingMode::Off;
}

// Color extraction algorithms
enum class ColorAlgorithm : uint8_t {
    WeightedAverage = 0,
    HSVAnalysis = 1,
    LabAnalysis = 2,
    KMeansClustering = 3,
    DominantColor = 4,
    SaturationWeighted = 5
};

inline const char* ColorAlgorithmToString(ColorAlgorithm algo) {
    switch (algo) {
        case ColorAlgorithm::WeightedAverage: return "Weighted Average";
        case ColorAlgorithm::HSVAnalysis: return "HSV Analysis";
        case ColorAlgorithm::LabAnalysis: return "CIELAB Analysis";
        case ColorAlgorithm::KMeansClustering: return "K-Means Clustering";
        case ColorAlgorithm::DominantColor: return "Dominant Color";
        case ColorAlgorithm::SaturationWeighted: return "Saturation Weighted";
    }
    return "Unknown";
}

// Profile configuration
struct Profile {
    std::string id;
    std::string name;
    std::string description;
    LightingMode mode = LightingMode::AmbientSync;
    ColorAlgorithm algorithm = ColorAlgorithm::DominantColor;
    uint32_t monitorId = 0;
    float intensity = 1.0f;         // 0.0 - 2.0
    float brightness = 1.0f;        // 0.0 - 1.0
    float saturation = 1.0f;        // 0.0 - 2.0
    float transitionSpeed = 0.5f;   // 0.0 - 1.0
    float smoothing = 0.7f;         // 0.0 - 1.0
    float darkSuppression = 0.1f;   // 0.0 - 0.5
    float highlightSuppression = 0.9f; // 0.5 - 1.0
    float sceneChangeThreshold = 0.3f; // 0.0 - 1.0
    uint32_t captureFps = 30;
    uint32_t outputFps = 60;
    ColorRGB staticColor = {255, 0, 0};  // For static mode
    bool enabled = true;
    std::chrono::system_clock::time_point created;
    std::chrono::system_clock::time_point modified;

    Profile() = default;
    Profile(const std::string& id_, const std::string& name_) : id(id_), name(name_) {
        created = std::chrono::system_clock::now();
        modified = created;
    }
};

// Application configuration
struct AppConfig {
    std::string version = VERSION_STRING;
    std::string activeProfileId = "default";
    bool startMinimized = false;
    bool startWithWindows = false;
    bool minimizeToTray = true;
    bool enableLogging = true;
    int logLevel = 2;  // 0=Error, 1=Warn, 2=Info, 3=Debug
    uint32_t globalCaptureFps = 30;
    uint32_t globalOutputFps = 60;
    std::vector<Profile> profiles;
    std::vector<MonitorInfo> monitors;
    KeyboardCapabilities keyboardCaps;

    AppConfig() {
        // Create default profiles
        profiles.emplace_back("default", "Default");
        profiles.back().description = "Balanced ambient lighting";

        profiles.emplace_back("gaming", "Gaming");
        profiles.back().description = "Responsive lighting for gaming";
        profiles.back().mode = LightingMode::Gaming;
        profiles.back().transitionSpeed = 0.8f;
        profiles.back().smoothing = 0.3f;
        profiles.back().captureFps = 60;
        profiles.back().outputFps = 60;

        profiles.emplace_back("movies", "Movies");
        profiles.back().description = "Smooth transitions for video content";
        profiles.back().mode = LightingMode::Cinematic;
        profiles.back().transitionSpeed = 0.2f;
        profiles.back().smoothing = 0.9f;
        profiles.back().captureFps = 30;
        profiles.back().outputFps = 30;

        profiles.emplace_back("desktop", "Desktop");
        profiles.back().description = "Subtle lighting for desktop use";
        profiles.back().mode = LightingMode::AverageColor;
        profiles.back().intensity = 0.5f;
        profiles.back().brightness = 0.6f;
        profiles.back().smoothing = 0.8f;

        profiles.emplace_back("minimal", "Minimal");
        profiles.back().description = "Minimal lighting";
        profiles.back().mode = LightingMode::Static;
        profiles.back().staticColor = {64, 64, 64};
        profiles.back().brightness = 0.3f;
    }
};

// Result types for operations
template<typename T>
struct Result {
    bool success = false;
    T value;
    std::string error;

    Result() = default;
    Result(T&& v) : success(true), value(std::move(v)) {}
    Result(const T& v) : success(true), value(v) {}
    Result(std::string&& e) : success(false), error(std::move(e)) {}
    Result(const std::string& e) : success(false), error(e) {}

    explicit operator bool() const noexcept { return success; }
    T& operator*() noexcept { return value; }
    const T& operator*() const noexcept { return value; }
    T* operator->() noexcept { return &value; }
    const T* operator->() const noexcept { return &value; }
};

// Specialization for void
template<>
struct Result<void> {
    bool success = false;
    std::string error;

    Result() = default;
    Result(std::string&& e) : success(false), error(std::move(e)) {}
    Result(const std::string& e) : success(false), error(e) {}
    static Result<void> Success() { return Result<void>(); }

    explicit operator bool() const noexcept { return success; }
};

// Callback types
using FrameCallback = std::function<void(const CaptureFrame&)>;
using ColorCallback = std::function<void(const ColorRGB&, const ColorRGB&, float)>;  // current, target, progress
using StatusCallback = std::function<void(const std::string&, int)>;  // message, level
using ErrorCallback = std::function<void(const std::string&)>;

// Logging levels
enum class LogLevel : int {
    Error = 0,
    Warn = 1,
    Info = 2,
    Debug = 3
};

// Color conversion functions
float ComputeLuminance(const ColorRGB& color) noexcept;
float ComputeSaturation(const ColorRGB& color) noexcept;
bool IsNearGrayscale(const ColorRGB& color, float threshold) noexcept;
ColorRGB ClampColor(const ColorRGB& color, float minVal, float maxVal) noexcept;
ColorRGB ApplyGamma(const ColorRGB& color, float gamma) noexcept;
ColorRGB ColorLerpLab(const ColorRGB& a, const ColorRGB& b, float t) noexcept;
float ColorDistanceLab(const ColorLab& a, const ColorLab& b) noexcept;

} // namespace NitroLight::Core