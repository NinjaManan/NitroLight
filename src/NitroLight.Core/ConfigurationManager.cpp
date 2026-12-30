#include "NitroLight.Core.hpp"
#include "JsonLite.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <windows.h>

namespace NitroLight::Core {

namespace fs = std::filesystem;
namespace JL = JsonLite;

// Helper for wstring <-> string conversion
inline std::string WStringToString(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) return "";
    std::string str(size - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &str[0], size, nullptr, nullptr);
    return str;
}

inline std::wstring StringToWString(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    if (size <= 0) return L"";
    std::wstring wstr(size - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
    return wstr;
}

// JSON serialization helpers
namespace JsonUtil {

using JsonValue = JL::JsonValue;

// ColorRGB
JsonValue ToJson(const ColorRGB& color) {
    JsonValue val;
    val["r"] = color.r;
    val["g"] = color.g;
    val["b"] = color.b;
    return val;
}

bool FromJson(const JsonValue& val, ColorRGB& color) {
    if (!val.IsObject()) return false;
    color.r = static_cast<uint8_t>(val.Get("r", 0));
    color.g = static_cast<uint8_t>(val.Get("g", 0));
    color.b = static_cast<uint8_t>(val.Get("b", 0));
    return true;
}

// ColorHSV
JsonValue ToJson(const ColorHSV& color) {
    JsonValue val;
    val["h"] = color.h;
    val["s"] = color.s;
    val["v"] = color.v;
    return val;
}

bool FromJson(const JsonValue& val, ColorHSV& color) {
    if (!val.IsObject()) return false;
    color.h = val.Get("h", 0.0f);
    color.s = val.Get("s", 0.0f);
    color.v = val.Get("v", 0.0f);
    return true;
}

// ColorLab
JsonValue ToJson(const ColorLab& color) {
    JsonValue val;
    val["l"] = color.l;
    val["a"] = color.a;
    val["b"] = color.b;
    return val;
}

bool FromJson(const JsonValue& val, ColorLab& color) {
    if (!val.IsObject()) return false;
    color.l = val.Get("l", 0.0f);
    color.a = val.Get("a", 0.0f);
    color.b = val.Get("b", 0.0f);
    return true;
}

// MonitorInfo
JsonValue ToJson(const MonitorInfo& monitor) {
    JsonValue val;
    val["id"] = static_cast<int>(monitor.id);
    val["name"] = WStringToString(monitor.name);
    val["deviceName"] = WStringToString(monitor.deviceName);
    val["x"] = monitor.x;
    val["y"] = monitor.y;
    val["width"] = static_cast<int>(monitor.width);
    val["height"] = static_cast<int>(monitor.height);
    val["refreshRate"] = static_cast<int>(monitor.refreshRate);
    val["dpiScale"] = monitor.dpiScale;
    val["isPrimary"] = monitor.isPrimary;
    val["isHDR"] = monitor.isHDR;
    return val;
}

bool FromJson(const JsonValue& val, MonitorInfo& monitor) {
    if (!val.IsObject()) return false;
    monitor.id = val.Get("id", 0u);
    monitor.name = StringToWString(val.Get("name", ""));
    monitor.deviceName = StringToWString(val.Get("deviceName", ""));
    monitor.x = val.Get("x", 0);
    monitor.y = val.Get("y", 0);
    monitor.width = val.Get("width", 0u);
    monitor.height = val.Get("height", 0u);
    monitor.refreshRate = val.Get("refreshRate", 60u);
    monitor.dpiScale = val.Get("dpiScale", 1.0f);
    monitor.isPrimary = val.Get("isPrimary", false);
    monitor.isHDR = val.Get("isHDR", false);
    return true;
}

// KeyboardZone
JsonValue ToJson(const KeyboardZone& zone) {
    JsonValue val;
    val["index"] = static_cast<int>(zone.index);
    val["name"] = zone.name;
    val["keyCount"] = static_cast<int>(zone.keyCount);
    val["keyIndices"] = JsonValue(JsonValue::Type::Array);
    auto& keyIndices = val["keyIndices"].AsArray();
    for (auto idx : zone.keyIndices) {
        keyIndices.push_back(JsonValue(static_cast<int>(idx)));
    }
    val["currentColor"] = ToJson(zone.currentColor);
    val["targetColor"] = ToJson(zone.targetColor);
    val["isControllable"] = zone.isControllable;
    return val;
}

bool FromJson(const JsonValue& val, KeyboardZone& zone) {
    if (!val.IsObject()) return false;
    zone.index = val.Get("index", 0u);
    zone.name = val.Get("name", "");
    zone.keyCount = val.Get("keyCount", 0u);
    zone.keyIndices.clear();
    if (val["keyIndices"].IsArray()) {
        for (const auto& idx : val["keyIndices"].AsArray()) {
            zone.keyIndices.push_back(idx.AsInt());
        }
    }
    FromJson(val["currentColor"], zone.currentColor);
    FromJson(val["targetColor"], zone.targetColor);
    zone.isControllable = val.Get("isControllable", true);
    return true;
}

// KeyboardCapabilities
JsonValue ToJson(const KeyboardCapabilities& caps) {
    JsonValue val;
    val["deviceId"] = caps.deviceId;
    val["modelName"] = caps.modelName;
    val["zoneCount"] = static_cast<int>(caps.zoneCount);
    val["keyCount"] = static_cast<int>(caps.keyCount);
    val["supportsPerKey"] = caps.supportsPerKey;
    val["supportsMultiZone"] = caps.supportsMultiZone;
    val["supportsBrightness"] = caps.supportsBrightness;
    val["minBrightness"] = static_cast<int>(caps.minBrightness);
    val["maxBrightness"] = static_cast<int>(caps.maxBrightness);
    val["hardwareBackend"] = caps.hardwareBackend;
    val["zones"] = JsonValue(JsonValue::Type::Array);
    auto& zones = val["zones"].AsArray();
    for (const auto& zone : caps.zones) {
        zones.push_back(ToJson(zone));
    }
    return val;
}

bool FromJson(const JsonValue& val, KeyboardCapabilities& caps) {
    if (!val.IsObject()) return false;
    caps.deviceId = val.Get("deviceId", "");
    caps.modelName = val.Get("modelName", "");
    caps.zoneCount = val.Get("zoneCount", 1u);
    caps.keyCount = val.Get("keyCount", 0u);
    caps.supportsPerKey = val.Get("supportsPerKey", false);
    caps.supportsMultiZone = val.Get("supportsMultiZone", false);
    caps.supportsBrightness = val.Get("supportsBrightness", true);
    caps.minBrightness = static_cast<uint8_t>(val.Get("minBrightness", 0u));
    caps.maxBrightness = static_cast<uint8_t>(val.Get("maxBrightness", 255u));
    caps.hardwareBackend = val.Get("hardwareBackend", "");
    caps.zones.clear();
    if (val["zones"].IsArray()) {
        for (const auto& zoneVal : val["zones"].AsArray()) {
            KeyboardZone zone;
            if (FromJson(zoneVal, zone)) {
                caps.zones.push_back(zone);
            }
        }
    }
    return true;
}

// Profile
JsonValue ToJson(const Profile& profile) {
    JsonValue val;
    val["id"] = profile.id;
    val["name"] = profile.name;
    val["description"] = profile.description;
    val["mode"] = static_cast<int>(profile.mode);
    val["algorithm"] = static_cast<int>(profile.algorithm);
    val["monitorId"] = static_cast<int>(profile.monitorId);
    val["intensity"] = profile.intensity;
    val["brightness"] = profile.brightness;
    val["saturation"] = profile.saturation;
    val["transitionSpeed"] = profile.transitionSpeed;
    val["smoothing"] = profile.smoothing;
    val["darkSuppression"] = profile.darkSuppression;
    val["highlightSuppression"] = profile.highlightSuppression;
    val["sceneChangeThreshold"] = profile.sceneChangeThreshold;
    val["captureFps"] = static_cast<int>(profile.captureFps);
    val["outputFps"] = static_cast<int>(profile.outputFps);
    val["staticColor"] = ToJson(profile.staticColor);
    val["enabled"] = profile.enabled;

    // Time points as ISO strings
    auto toISO = [](const std::chrono::system_clock::time_point& tp) -> std::string {
        auto time = std::chrono::system_clock::to_time_t(tp);
        std::stringstream ss;
        ss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%SZ");
        return ss.str();
    };

    val["created"] = toISO(profile.created);
    val["modified"] = toISO(profile.modified);
    return val;
}

bool FromJson(const JsonValue& val, Profile& profile) {
    if (!val.IsObject()) return false;
    profile.id = val.Get("id", "");
    profile.name = val.Get("name", "");
    profile.description = val.Get("description", "");
    profile.mode = static_cast<LightingMode>(val.Get("mode", 0));
    profile.algorithm = static_cast<ColorAlgorithm>(val.Get("algorithm", 0));
    profile.monitorId = val.Get("monitorId", 0u);
    profile.intensity = val.Get("intensity", 1.0f);
    profile.brightness = val.Get("brightness", 1.0f);
    profile.saturation = val.Get("saturation", 1.0f);
    profile.transitionSpeed = val.Get("transitionSpeed", 0.5f);
    profile.smoothing = val.Get("smoothing", 0.7f);
    profile.darkSuppression = val.Get("darkSuppression", 0.1f);
    profile.highlightSuppression = val.Get("highlightSuppression", 0.9f);
    profile.sceneChangeThreshold = val.Get("sceneChangeThreshold", 0.3f);
    profile.captureFps = val.Get("captureFps", 30u);
    profile.outputFps = val.Get("outputFps", 60u);
    FromJson(val["staticColor"], profile.staticColor);
    profile.enabled = val.Get("enabled", true);

    // Parse time points
    auto fromISO = [](const std::string& str) -> std::chrono::system_clock::time_point {
        std::tm tm = {};
        std::stringstream ss(str);
        ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
        if (ss.fail()) return std::chrono::system_clock::now();
        return std::chrono::system_clock::from_time_t(std::mktime(&tm));
    };

    if (val.Find("created")) {
        profile.created = fromISO(val.Get("created", ""));
    } else {
        profile.created = std::chrono::system_clock::now();
    }
    if (val.Find("modified")) {
        profile.modified = fromISO(val.Get("modified", ""));
    } else {
        profile.modified = profile.created;
    }
    return true;
}

// AppConfig
JsonValue ToJson(const AppConfig& config) {
    JsonValue val;
    val["version"] = config.version;
    val["activeProfileId"] = config.activeProfileId;
    val["startMinimized"] = config.startMinimized;
    val["startWithWindows"] = config.startWithWindows;
    val["minimizeToTray"] = config.minimizeToTray;
    val["enableLogging"] = config.enableLogging;
    val["logLevel"] = config.logLevel;
    val["globalCaptureFps"] = static_cast<int>(config.globalCaptureFps);
    val["globalOutputFps"] = static_cast<int>(config.globalOutputFps);

    val["profiles"] = JsonValue(JsonValue::Type::Array);
    auto& profiles = val["profiles"].AsArray();
    for (const auto& profile : config.profiles) {
        profiles.push_back(ToJson(profile));
    }

    val["monitors"] = JsonValue(JsonValue::Type::Array);
    auto& monitors = val["monitors"].AsArray();
    for (const auto& monitor : config.monitors) {
        monitors.push_back(ToJson(monitor));
    }

    val["keyboardCaps"] = ToJson(config.keyboardCaps);

    return val;
}

bool FromJson(const JsonValue& val, AppConfig& config) {
    if (!val.IsObject()) return false;
    config.version = val.Get("version", VERSION_STRING);
    config.activeProfileId = val.Get("activeProfileId", "default");
    config.startMinimized = val.Get("startMinimized", false);
    config.startWithWindows = val.Get("startWithWindows", false);
    config.minimizeToTray = val.Get("minimizeToTray", true);
    config.enableLogging = val.Get("enableLogging", true);
    config.logLevel = val.Get("logLevel", 2);
    config.globalCaptureFps = val.Get("globalCaptureFps", 30u);
    config.globalOutputFps = val.Get("globalOutputFps", 60u);

    config.profiles.clear();
    if (val["profiles"].IsArray()) {
        const auto& profilesArr = val["profiles"].AsArray();
        for (const auto& profileVal : profilesArr) {
            Profile profile;
            if (FromJson(profileVal, profile)) {
                config.profiles.push_back(std::move(profile));
            }
        }
    }

    config.monitors.clear();
    if (val["monitors"].IsArray()) {
        const auto& monitorsArr = val["monitors"].AsArray();
        for (const auto& monitorVal : monitorsArr) {
            MonitorInfo monitor;
            if (FromJson(monitorVal, monitor)) {
                config.monitors.push_back(monitor);
            }
        }
    }

    FromJson(val["keyboardCaps"], config.keyboardCaps);

    return true;
}

} // namespace JsonUtil

// Configuration Manager
class ConfigurationManager {
public:
    ConfigurationManager() {
        InitializeConfigPath();
    }

    ~ConfigurationManager() = default;

    // Load configuration from file
    Result<AppConfig> Load() {
        try {
            if (!fs::exists(configPath_)) {
                // Return default config if file doesn't exist
                AppConfig defaultConfig;
                return Result<AppConfig>(std::move(defaultConfig));
            }

            std::ifstream file(configPath_);
            if (!file.is_open()) {
                return Result<AppConfig>("Failed to open config file: " + configPath_.string());
            }

            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string jsonStr = buffer.str();

            std::string errors;
            JL::JsonValue root = JL::JsonParser::Parse(jsonStr);
            if (root.IsNull() && !jsonStr.empty()) {
                return Result<AppConfig>("Failed to parse JSON");
            }

            AppConfig config;
            if (!JsonUtil::FromJson(root, config)) {
                return Result<AppConfig>("Failed to deserialize configuration");
            }

            // Migrate if version differs
            if (config.version != VERSION_STRING) {
                MigrateConfig(config);
            }

            return Result<AppConfig>(std::move(config));
        }
        catch (const std::exception& e) {
            return Result<AppConfig>(std::string("Exception loading config: ") + e.what());
        }
    }

    // Save configuration to file
    Result<void> Save(const AppConfig& config) {
        try {
            // Ensure directory exists
            fs::create_directories(configPath_.parent_path());

            JL::JsonValue root = JsonUtil::ToJson(config);
            std::string jsonStr = root.ToString(true);

            // Write to temporary file first, then rename for atomicity
            fs::path tempPath = configPath_;
            tempPath += ".tmp";

            {
                std::ofstream file(tempPath);
                if (!file.is_open()) {
                    return Result<void>("Failed to open temp config file for writing");
                }
                file << jsonStr;
            }

            // Atomic rename
            fs::rename(tempPath, configPath_);
            return Result<void>();
        }
        catch (const std::exception& e) {
            return Result<void>(std::string("Exception saving config: ") + e.what());
        }
    }

    // Get config file path
    const fs::path& GetConfigPath() const noexcept {
        return configPath_;
    }

    // Reset to defaults
    Result<void> ResetToDefaults() {
        AppConfig defaultConfig;
        return Save(defaultConfig);
    }

private:
    fs::path configPath_;

    void InitializeConfigPath() {
        // Use %LOCALAPPDATA%\NitroLight\config.json
        char* localAppData = nullptr;
        size_t len = 0;
        if (_dupenv_s(&localAppData, &len, "LOCALAPPDATA") == 0 && localAppData) {
            configPath_ = fs::path(localAppData) / "NitroLight" / "config.json";
            free(localAppData);
        } else {
            // Fallback to current directory
            configPath_ = fs::current_path() / "config.json";
        }
    }

    void MigrateConfig(AppConfig& config) {
        // Version migration logic here
        // For now, just update version
        config.version = VERSION_STRING;
    }
};

// Global instance access
ConfigurationManager& GetConfigurationManager() {
    static ConfigurationManager instance;
    return instance;
}

// Convenience functions
Result<AppConfig> LoadConfig() {
    return GetConfigurationManager().Load();
}

Result<void> SaveConfig(const AppConfig& config) {
    return GetConfigurationManager().Save(config);
}

} // namespace NitroLight::Core