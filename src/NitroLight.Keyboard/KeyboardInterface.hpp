#pragma once

#include <NitroLight.Core.hpp>
#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <mutex>
#include <queue>
#include <optional>
#include <windows.h>

namespace NitroLight::Keyboard {

// Hardware backend types
enum class HardwareBackend : uint8_t {
    Unknown = 0,
    AcerEC = 1,           // Acer Embedded Controller direct access
    AcerWMI = 2,          // Acer WMI interface
    AcerHID = 3,          // Acer HID interface
    GenericHID = 4,       // Generic HID RGB device
    OpenRGB = 5,          // OpenRGB SDK
    RazerChroma = 6,      // Razer Chroma SDK
    LogitechGHub = 7,     // Logitech G Hub SDK
    CorsairiCUE = 8,      // Corsair iCUE SDK
    Simulation = 99       // Simulation mode for testing
};

inline const char* HardwareBackendToString(HardwareBackend backend) {
    switch (backend) {
        case HardwareBackend::Unknown: return "Unknown";
        case HardwareBackend::AcerEC: return "Acer EC";
        case HardwareBackend::AcerWMI: return "Acer WMI";
        case HardwareBackend::AcerHID: return "Acer HID";
        case HardwareBackend::GenericHID: return "Generic HID";
        case HardwareBackend::OpenRGB: return "OpenRGB";
        case HardwareBackend::RazerChroma: return "Razer Chroma";
        case HardwareBackend::LogitechGHub: return "Logitech G Hub";
        case HardwareBackend::CorsairiCUE: return "Corsair iCUE";
        case HardwareBackend::Simulation: return "Simulation";
    }
    return "Unknown";
}

// Keyboard device info
struct KeyboardDevice {
    std::string devicePath;
    std::string hardwareId;
    std::string friendlyName;
    std::string manufacturer;
    std::string model;
    HardwareBackend backend = HardwareBackend::Unknown;
    uint16_t vendorId = 0;
    uint16_t productId = 0;
    uint16_t version = 0;
    bool isConnected = false;
};

// RGB command types
enum class RGBCommandType : uint8_t {
    SetZoneColor = 0,     // Set color for a specific zone
    SetAllZones = 1,      // Set color for all zones
    SetPerKey = 2,        // Set per-key colors
    SetBrightness = 3,    // Set global brightness
    SetMode = 4,          // Set lighting mode (static, breathing, wave, etc.)
    SaveToDevice = 5,     // Save current state to device memory
    GetStatus = 6         // Query device status
};

// RGB command
struct RGBCommand {
    RGBCommandType type = RGBCommandType::SetAllZones;
    uint32_t zoneIndex = 0;
    Core::ColorRGB color = {0, 0, 0};
    std::vector<Core::ColorRGB> perKeyColors;
    uint8_t brightness = 255;
    uint8_t mode = 0;
    uint32_t transitionMs = 0;
    uint64_t sequenceId = 0;
    std::chrono::steady_clock::time_point timestamp;
};

// Command result
struct CommandResult {
    bool success = false;
    std::string error;
    uint64_t sequenceId = 0;
    std::chrono::steady_clock::time_point completedAt;
};

// Keyboard status
struct KeyboardStatus {
    bool isConnected = false;
    bool isBusy = false;
    uint8_t currentBrightness = 255;
    uint8_t currentMode = 0;
    std::vector<Core::ColorRGB> currentZoneColors;
    std::string lastError;
    std::chrono::steady_clock::time_point lastUpdate;
    uint64_t commandsSent = 0;
    uint64_t commandsSucceeded = 0;
    uint64_t commandsFailed = 0;
};

// Keyboard capabilities (extends Core::KeyboardCapabilities)
struct KeyboardCapabilities : Core::KeyboardCapabilities {
    std::vector<uint8_t> supportedModes;  // Mode IDs supported by hardware
    uint32_t maxTransitionMs = 0;
    bool supportsPersistentStorage = false;
    std::string firmwareVersion;
    std::string hardwareRevision;
};

// Callbacks
using CommandCallback = std::function<void(const CommandResult&)>;
using StatusCallback = std::function<void(const KeyboardStatus&)>;
using DeviceChangeCallback = std::function<void(const KeyboardDevice&, bool)>; // device, connected

// Keyboard hardware interface
class IKeyboardBackend {
public:
    virtual ~IKeyboardBackend() = default;

    // Backend identification
    virtual HardwareBackend GetBackendType() const noexcept = 0;
    virtual std::string GetBackendName() const noexcept = 0;
    virtual std::string GetBackendVersion() const noexcept = 0;

    // Device enumeration
    virtual std::vector<KeyboardDevice> EnumerateDevices() = 0;

    // Connect to a device
    virtual HRESULT Connect(const KeyboardDevice& device) = 0;

    // Disconnect
    virtual HRESULT Disconnect() = 0;

    // Check connection
    virtual bool IsConnected() const noexcept = 0;

    // Get connected device info
    virtual KeyboardDevice GetConnectedDevice() const = 0;

    // Get capabilities
    virtual KeyboardCapabilities GetCapabilities() const = 0;

    // Send RGB command
    virtual HRESULT SendCommand(const RGBCommand& command, CommandCallback callback = nullptr) = 0;

    // Send multiple commands as a batch
    virtual HRESULT SendCommands(const std::vector<RGBCommand>& commands, CommandCallback callback = nullptr) = 0;

    // Get current status
    virtual KeyboardStatus GetStatus() const = 0;

    // Set callbacks
    virtual void SetStatusCallback(StatusCallback callback) = 0;
    virtual void SetDeviceChangeCallback(DeviceChangeCallback callback) = 0;

    // Start/stop status polling
    virtual HRESULT StartPolling(uint32_t intervalMs = 1000) = 0;
    virtual HRESULT StopPolling() = 0;

    // Device-specific operations
    virtual HRESULT SetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs = 0) = 0;
    virtual HRESULT SetAllZones(const Core::ColorRGB& color, uint32_t transitionMs = 0) = 0;
    virtual HRESULT SetPerKeyColors(const std::vector<Core::ColorRGB>& colors) = 0;
    virtual HRESULT SetBrightness(uint8_t brightness) = 0;
    virtual HRESULT SetMode(uint8_t mode, uint32_t speed = 0) = 0;
    virtual HRESULT SaveToDevice() = 0;

    // Diagnostic
    virtual std::string GetDiagnostics() const = 0;
};

// Keyboard manager - high-level interface
class KeyboardManager {
public:
    KeyboardManager();
    ~KeyboardManager();

    // Initialize
    HRESULT Initialize();

    // Shutdown
    void Shutdown();

    // Detect Acer Nitro keyboard
    std::vector<KeyboardDevice> DetectAcerKeyboards();

    // Auto-detect and connect
    HRESULT AutoConnect();

    // Connect to specific device
    HRESULT Connect(const KeyboardDevice& device);

    // Disconnect
    HRESULT Disconnect();

    // Check if connected
    bool IsConnected() const noexcept;

    // Get connected device
    KeyboardDevice GetConnectedDevice() const;

    // Get capabilities
    KeyboardCapabilities GetCapabilities() const;

    // Set zone color (high-level)
    HRESULT SetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs = 0);

    // Set all zones
    HRESULT SetAllZones(const Core::ColorRGB& color, uint32_t transitionMs = 0);

    // Set per-key colors
    HRESULT SetPerKeyColors(const std::vector<Core::ColorRGB>& colors);

    // Set brightness
    HRESULT SetBrightness(uint8_t brightness);

    // Set mode
    HRESULT SetMode(uint8_t mode, uint32_t speed = 0);

    // Apply spatial colors from color engine
    HRESULT ApplySpatialColors(const Core::SpatialColorGrid& grid);

    // Apply single color (for single-zone keyboards)
    HRESULT ApplyColor(const Core::ColorRGB& color, uint32_t transitionMs = 0);

    // Get status
    KeyboardStatus GetStatus() const;

    // Set callbacks
    void SetCommandCallback(CommandCallback callback);
    void SetStatusCallback(StatusCallback callback);
    void SetDeviceChangeCallback(DeviceChangeCallback callback);

    // Get active backend
    HardwareBackend GetActiveBackend() const noexcept;

    // Get diagnostics
    std::string GetDiagnostics() const;

    // Simulation mode (for testing without hardware)
    void EnableSimulationMode(bool enable);
    bool IsSimulationMode() const noexcept;

private:
    std::unique_ptr<IKeyboardBackend> backend_;
    HardwareBackend activeBackend_ = HardwareBackend::Unknown;
    KeyboardDevice connectedDevice_;
    KeyboardCapabilities capabilities_;
    KeyboardStatus status_;
    bool simulationMode_ = false;
    mutable std::mutex mutex_;

    CommandCallback commandCallback_;
    StatusCallback statusCallback_;
    DeviceChangeCallback deviceChangeCallback_;

    // Backend detection and creation
    HRESULT DetectAndCreateBackend();
    std::unique_ptr<IKeyboardBackend> CreateBackend(HardwareBackend type);
    HardwareBackend DetectBestBackend(const KeyboardDevice& device);

    // Simulation backend
    class SimulationBackend;
    std::unique_ptr<SimulationBackend> simulationBackend_;
};

// Factory function
std::unique_ptr<KeyboardManager> CreateKeyboardManager();

} // namespace NitroLight::Keyboard