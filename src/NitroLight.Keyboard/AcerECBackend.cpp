#include "KeyboardInterface.hpp"
#include <wbemidl.h>
#include <comdef.h>
#include <wrl/client.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <devguid.h>
#include <initguid.h>
#include <vector>
#include <string>
#include <memory>
#include <mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <queue>
#include <functional>
#include <sstream>
#include <iomanip>
#include <winreg.h>

#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")
#pragma comment(lib, "oleaut32.lib")

using Microsoft::WRL::ComPtr;

namespace NitroLight::Keyboard {

// Acer EC register definitions (based on reverse-engineered data)
// Note: These registers vary by model. This is a best-effort implementation.
namespace AcerEC {
    // EC Command/Status ports
    constexpr uint16_t EC_COMMAND_PORT = 0x66;
    constexpr uint16_t EC_DATA_PORT = 0x62;
    constexpr uint16_t EC_STATUS_PORT = 0x66;

    // EC Commands
    constexpr uint8_t EC_CMD_READ = 0x80;
    constexpr uint8_t EC_CMD_WRITE = 0x81;
    constexpr uint8_t EC_CMD_QUERY = 0x84;

    // Keyboard RGB registers (model-specific)
    // These are common offsets for Acer Nitro keyboards
    constexpr uint8_t RGB_CTRL_REG = 0x00;      // RGB control register
    constexpr uint8_t RGB_MODE_REG = 0x01;      // Mode register
    constexpr uint8_t RGB_BRIGHTNESS_REG = 0x02; // Brightness register
    constexpr uint8_t RGB_ZONE_START = 0x10;    // Zone color registers start
    constexpr uint8_t RGB_ZONE_COUNT = 4;       // Typical zone count for Nitro

    // RGB Modes
    constexpr uint8_t MODE_OFF = 0x00;
    constexpr uint8_t MODE_STATIC = 0x01;
    constexpr uint8_t MODE_BREATHING = 0x02;
    constexpr uint8_t MODE_WAVE = 0x03;
    constexpr uint8_t MODE_RAINBOW = 0x04;
    constexpr uint8_t MODE_CUSTOM = 0x0F;

    // Status bits
    constexpr uint8_t STATUS_OBF = 0x01;  // Output buffer full
    constexpr uint8_t STATUS_IBF = 0x02;  // Input buffer full
    constexpr uint8_t STATUS_FLAG = 0x08; // Command/data flag
}

// WMI namespace for Acer
constexpr wchar_t ACER_WMI_NAMESPACE[] = L"root\\wmi";
constexpr wchar_t ACER_WMI_CLASS[] = L"AcerKeyboardBacklight";

// HID usage pages for RGB keyboards
constexpr USHORT HID_USAGE_PAGE_RGB = 0xFF00;  // Vendor-defined
constexpr USHORT HID_USAGE_KEYBOARD_RGB = 0x0061;

// Acer EC Backend Implementation
class AcerECBackend final : public IKeyboardBackend {
public:
    AcerECBackend() = default;
    ~AcerECBackend() {
        Disconnect();
    }

    HardwareBackend GetBackendType() const noexcept override {
        return HardwareBackend::AcerEC;
    }

    std::string GetBackendName() const noexcept override {
        return "Acer Embedded Controller";
    }

    std::string GetBackendVersion() const noexcept override {
        return "1.0.0";
    }

    std::vector<KeyboardDevice> EnumerateDevices() override {
        std::vector<KeyboardDevice> devices;

        // Try to detect Acer keyboard via WMI first
        auto wmiDevices = EnumerateViaWMI();
        devices.insert(devices.end(), wmiDevices.begin(), wmiDevices.end());

        // Try HID enumeration
        auto hidDevices = EnumerateViaHID();
        devices.insert(devices.end(), hidDevices.begin(), hidDevices.end());

        // Try EC direct detection
        auto ecDevices = EnumerateViaEC();
        devices.insert(devices.end(), ecDevices.begin(), ecDevices.end());

        // Deduplicate
        std::sort(devices.begin(), devices.end(),
            [](const KeyboardDevice& a, const KeyboardDevice& b) {
                return a.hardwareId < b.hardwareId;
            });
        devices.erase(std::unique(devices.begin(), devices.end(),
            [](const KeyboardDevice& a, const KeyboardDevice& b) {
                return a.hardwareId == b.hardwareId;
            }), devices.end());

        return devices;
    }

    HRESULT Connect(const KeyboardDevice& device) override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (connected_) {
            return E_ILLEGAL_STATE_CHANGE;
        }

        device_ = device;

        // Try to initialize EC access
        HRESULT hr = InitializeECAccess();
        if (FAILED(hr)) {
            // Try WMI fallback
            hr = InitializeWMI();
            if (FAILED(hr)) {
                // Try HID fallback
                hr = InitializeHID();
            }
        }

        if (SUCCEEDED(hr)) {
            connected_ = true;
            connectedDevice_ = device;

            // Detect capabilities
            DetectCapabilities();

            // Start polling
            StartPolling(1000);
        }

        return hr;
    }

    HRESULT Disconnect() override {
        std::lock_guard<std::mutex> lock(mutex_);

        StopPolling();

        if (wmiInitialized_) {
            CleanupWMI();
        }

        if (hidHandle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(hidHandle_);
            hidHandle_ = INVALID_HANDLE_VALUE;
        }

        connected_ = false;
        connectedDevice_ = KeyboardDevice{};
        capabilities_ = KeyboardCapabilities{};

        return S_OK;
    }

    bool IsConnected() const noexcept override {
        return connected_;
    }

    KeyboardDevice GetConnectedDevice() const override {
        return connectedDevice_;
    }

    KeyboardCapabilities GetCapabilities() const override {
        return capabilities_;
    }

    HRESULT SendCommand(const RGBCommand& command, CommandCallback callback) override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!connected_) {
            return E_ILLEGAL_STATE_CHANGE;
        }

        CommandResult result;
        result.sequenceId = command.sequenceId;
        result.completedAt = std::chrono::steady_clock::now();

        HRESULT hr = S_OK;
        switch (command.type) {
            case RGBCommandType::SetZoneColor:
                hr = ECSetZoneColor(command.zoneIndex, command.color, command.transitionMs, callback);
                break;
            case RGBCommandType::SetAllZones:
                hr = ECSetAllZones(command.color, command.transitionMs, callback);
                break;
            case RGBCommandType::SetPerKey:
                hr = ECSetPerKeyColors(command.perKeyColors, callback);
                break;
            case RGBCommandType::SetBrightness:
                hr = ECSetBrightness(command.brightness, callback);
                break;
            case RGBCommandType::SetMode:
                hr = ECSetMode(command.mode, callback);
                break;
            case RGBCommandType::SaveToDevice:
                hr = ECSaveToDevice(callback);
                break;
            case RGBCommandType::GetStatus:
                hr = ECGetStatus(callback);
                break;
            default:
                hr = E_NOTIMPL;
        }

        result.success = SUCCEEDED(hr);
        if (FAILED(hr)) {
            result.error = "Command failed: 0x" + std::to_string(hr);
        }

        status_.commandsSent++;
        if (SUCCEEDED(hr)) {
            status_.commandsSucceeded++;
        } else {
            status_.commandsFailed++;
            status_.lastError = result.error;
        }
        status_.lastUpdate = std::chrono::steady_clock::now();

        if (callback) {
            callback(result);
        }

        return hr;
    }

    HRESULT SendCommands(const std::vector<RGBCommand>& commands, CommandCallback callback) override {
        HRESULT hr = S_OK;
        for (const auto& cmd : commands) {
            hr = SendCommand(cmd, nullptr);
            if (FAILED(hr)) break;
        }

        if (callback) {
            CommandResult result;
            result.success = SUCCEEDED(hr);
            result.sequenceId = commands.empty() ? 0 : commands.back().sequenceId;
            result.completedAt = std::chrono::steady_clock::now();
            if (FAILED(hr)) {
                result.error = "Batch command failed: 0x" + std::to_string(hr);
            }
            callback(result);
        }

        return hr;
    }

    KeyboardStatus GetStatus() const override {
        std::lock_guard<std::mutex> lock(mutex_);
        return status_;
    }

    void SetStatusCallback(StatusCallback callback) override {
        statusCallback_ = std::move(callback);
    }

    void SetDeviceChangeCallback(DeviceChangeCallback callback) override {
        deviceChangeCallback_ = std::move(callback);
    }

    HRESULT StartPolling(uint32_t intervalMs = 1000) override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (polling_) return S_OK;

        polling_ = true;
        stopPolling_ = false;
        pollIntervalMs_ = intervalMs;

        pollThread_ = std::thread(&AcerECBackend::PollLoop, this);

        return S_OK;
    }

    HRESULT StopPolling() override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!polling_) return S_OK;

        stopPolling_ = true;
        polling_ = false;

        if (pollThread_.joinable()) {
            pollThread_.join();
        }

        return S_OK;
    }

    HRESULT SetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs = 0) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetZoneColor;
        cmd.zoneIndex = zoneIndex;
        cmd.color = color;
        cmd.transitionMs = transitionMs;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    HRESULT SetAllZones(const Core::ColorRGB& color, uint32_t transitionMs = 0) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetAllZones;
        cmd.color = color;
        cmd.transitionMs = transitionMs;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    HRESULT SetPerKeyColors(const std::vector<Core::ColorRGB>& colors) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetPerKey;
        cmd.perKeyColors = colors;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    HRESULT SetBrightness(uint8_t brightness) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetBrightness;
        cmd.brightness = brightness;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    HRESULT SetMode(uint8_t mode, uint32_t speed = 0) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetMode;
        cmd.mode = mode;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    HRESULT SaveToDevice() override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SaveToDevice;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd, nullptr);
    }

    std::string GetDiagnostics() const override {
        std::ostringstream oss;
        oss << "=== Acer EC Backend Diagnostics ===\n";
        oss << "Connected: " << (connected_ ? "Yes" : "No") << "\n";
        if (connected_) {
            oss << "Device: " << connectedDevice_.friendlyName << "\n";
            oss << "Hardware ID: " << connectedDevice_.hardwareId << "\n";
            oss << "Backend: " << HardwareBackendToString(connectedDevice_.backend) << "\n";
            oss << "Vendor ID: 0x" << std::hex << connectedDevice_.vendorId << "\n";
            oss << "Product ID: 0x" << std::hex << connectedDevice_.productId << "\n";
            oss << "Zones: " << capabilities_.zoneCount << "\n";
            oss << "Per-key: " << (capabilities_.supportsPerKey ? "Yes" : "No") << "\n";
            oss << "Multi-zone: " << (capabilities_.supportsMultiZone ? "Yes" : "No") << "\n";
            oss << "Brightness: " << (capabilities_.supportsBrightness ? "Yes" : "No") << "\n";
            oss << "WMI: " << (wmiInitialized_ ? "Active" : "Inactive") << "\n";
            oss << "HID: " << (hidHandle_ != INVALID_HANDLE_VALUE ? "Active" : "Inactive") << "\n";
            oss << "EC Access: " << (ecAccessAvailable_ ? "Available" : "Unavailable") << "\n";
        }
        oss << "Commands sent: " << status_.commandsSent << "\n";
        oss << "Commands succeeded: " << status_.commandsSucceeded << "\n";
        oss << "Commands failed: " << status_.commandsFailed << "\n";
        if (!status_.lastError.empty()) {
            oss << "Last error: " << status_.lastError << "\n";
        }
        return oss.str();
    }

private:
    mutable std::mutex mutex_;
    bool connected_ = false;
    KeyboardDevice device_;
    KeyboardDevice connectedDevice_;
    KeyboardCapabilities capabilities_;
    KeyboardStatus status_;
    uint64_t nextSequenceId_ = 1;

    // EC Access
    bool ecAccessAvailable_ = false;
    HANDLE driverHandle_ = INVALID_HANDLE_VALUE;

    // WMI
    bool wmiInitialized_ = false;
    IWbemServices* wmiServices_ = nullptr;
    IWbemClassObject* wmiClass_ = nullptr;

    // HID
    HANDLE hidHandle_ = INVALID_HANDLE_VALUE;
    HIDD_ATTRIBUTES hidAttributes_{};
    std::vector<BYTE> hidOutputReport_;
    std::vector<BYTE> hidInputReport_;

    // Polling
    bool polling_ = false;
    bool stopPolling_ = false;
    uint32_t pollIntervalMs_ = 1000;
    std::thread pollThread_;

    // Callbacks
    StatusCallback statusCallback_;
    DeviceChangeCallback deviceChangeCallback_;

    // EC I/O functions
    bool ECWaitReady(bool forWrite) {
        // This requires kernel driver or port I/O privileges
        // For user-mode, we need a driver like WinRing0, InpOut32, or custom driver
        // This is a placeholder - actual implementation needs kernel driver
        return false;
    }

    bool ECWriteByte(uint8_t port, uint8_t value) {
        // Requires kernel driver
        return false;
    }

    bool ECReadByte(uint8_t port, uint8_t& value) {
        // Requires kernel driver
        return false;
    }

    HRESULT InitializeECAccess() {
        // Try to load a kernel driver for EC access
        // Options: WinRing0, InpOut32, custom signed driver
        // For now, mark as unavailable
        ecAccessAvailable_ = false;
        return E_NOTIMPL;
    }

    HRESULT InitializeWMI() {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
            return hr;
        }

        hr = CoInitializeSecurity(nullptr, -1, nullptr, nullptr,
            RPC_C_AUTHN_LEVEL_DEFAULT, RPC_C_IMP_LEVEL_IMPERSONATE,
            nullptr, EOAC_NONE, nullptr);
        if (FAILED(hr)) {
            return hr;
        }

        ComPtr<IWbemLocator> locator;
        hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&locator));
        if (FAILED(hr)) {
            return hr;
        }

        hr = locator->ConnectServer(
            _bstr_t(ACER_WMI_NAMESPACE),
            nullptr, nullptr, nullptr,
            0, nullptr, nullptr, &wmiServices_);
        if (FAILED(hr)) {
            return hr;
        }

        hr = CoSetProxyBlanket(wmiServices_, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
            nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
            nullptr, EOAC_NONE);
        if (FAILED(hr)) {
            return hr;
        }

        // Get the Acer keyboard backlight class
        hr = wmiServices_->GetObject(_bstr_t(ACER_WMI_CLASS), 0, nullptr, &wmiClass_, nullptr);
        if (FAILED(hr)) {
            // Try alternative class names
            const wchar_t* altClasses[] = {
                L"AcerHotkey",
                L"WmiMonitorBrightness",
                L"ACPI\\ACER0001"
            };
            for (const auto* cls : altClasses) {
                hr = wmiServices_->GetObject(_bstr_t(cls), 0, nullptr, &wmiClass_, nullptr);
                if (SUCCEEDED(hr)) break;
            }
        }

        wmiInitialized_ = SUCCEEDED(hr);
        return hr;
    }

    void CleanupWMI() {
        if (wmiClass_) {
            wmiClass_->Release();
            wmiClass_ = nullptr;
        }
        if (wmiServices_) {
            wmiServices_->Release();
            wmiServices_ = nullptr;
        }
        wmiInitialized_ = false;
    }

    HRESULT InitializeHID() {
        // Enumerate HID devices and find Acer keyboard
        GUID hidGuid;
        HidD_GetHidGuid(&hidGuid);

        HDEVINFO devInfo = SetupDiGetClassDevs(&hidGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (devInfo == INVALID_HANDLE_VALUE) {
            return HRESULT_FROM_WIN32(GetLastError());
        }

        SP_DEVICE_INTERFACE_DATA ifaceData{};
        ifaceData.cbSize = sizeof(ifaceData);

        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devInfo, nullptr, &hidGuid, i, &ifaceData); ++i) {
            DWORD requiredSize = 0;
            SetupDiGetDeviceInterfaceDetail(devInfo, &ifaceData, nullptr, 0, &requiredSize, nullptr);

            std::vector<BYTE> buffer(requiredSize);
            PSP_DEVICE_INTERFACE_DETAIL_DATA detail = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA>(buffer.data());
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

            SP_DEVINFO_DATA devInfoData{};
            devInfoData.cbSize = sizeof(devInfoData);

            if (!SetupDiGetDeviceInterfaceDetail(devInfo, &ifaceData, detail, requiredSize, nullptr, &devInfoData)) {
                continue;
            }

            // Open device
            HANDLE handle = CreateFile(detail->DevicePath,
                GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr, OPEN_EXISTING, 0, nullptr);

            if (handle == INVALID_HANDLE_VALUE) continue;

            // Check if it's an Acer keyboard
            HIDD_ATTRIBUTES attrs{};
            attrs.Size = sizeof(attrs);
            if (HidD_GetAttributes(handle, &attrs)) {
                // Check for Acer vendor ID (0x04D0 for Acer) or keyboard usage
                if (attrs.VendorID == 0x04D0 || attrs.VendorID == 0x0764) { // Acer or maybe other
                    // Get capabilities
                    PHIDP_PREPARSED_DATA preparsed = nullptr;
                    if (HidD_GetPreparsedData(handle, &preparsed)) {
                        HIDP_CAPS caps{};
                        if (HidP_GetCaps(preparsed, &caps) == HIDP_STATUS_SUCCESS) {
                            if (caps.UsagePage == 0x01 && caps.Usage == 0x06) { // Keyboard
                                // Check for vendor-defined usage page for RGB
                                hidHandle_ = handle;
                                hidAttributes_ = attrs;
                                hidOutputReport_.resize(caps.OutputReportByteLength);
                                hidInputReport_.resize(caps.InputReportByteLength);
                                SetupDiDestroyDeviceInfoList(devInfo);
                                return S_OK;
                            }
                        }
                        HidD_FreePreparsedData(preparsed);
                    }
                }
            }

            CloseHandle(handle);
        }

        SetupDiDestroyDeviceInfoList(devInfo);
        return E_NOTIMPL;
    }

    std::vector<KeyboardDevice> EnumerateViaWMI() {
        std::vector<KeyboardDevice> devices;
        // WMI enumeration would go here
        return devices;
    }

    std::vector<KeyboardDevice> EnumerateViaHID() {
        std::vector<KeyboardDevice> devices;

        GUID hidGuid;
        HidD_GetHidGuid(&hidGuid);

        HDEVINFO devInfo = SetupDiGetClassDevs(&hidGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (devInfo == INVALID_HANDLE_VALUE) return devices;

        SP_DEVICE_INTERFACE_DATA ifaceData{};
        ifaceData.cbSize = sizeof(ifaceData);

        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devInfo, nullptr, &hidGuid, i, &ifaceData); ++i) {
            DWORD requiredSize = 0;
            SetupDiGetDeviceInterfaceDetail(devInfo, &ifaceData, nullptr, 0, &requiredSize, nullptr);

            std::vector<BYTE> buffer(requiredSize);
            PSP_DEVICE_INTERFACE_DETAIL_DATA detail = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA>(buffer.data());
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

            SP_DEVINFO_DATA devInfoData{};
            devInfoData.cbSize = sizeof(devInfoData);

            if (!SetupDiGetDeviceInterfaceDetail(devInfo, &ifaceData, detail, requiredSize, nullptr, &devInfoData)) {
                continue;
            }

            HANDLE handle = CreateFile(detail->DevicePath,
                GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr, OPEN_EXISTING, 0, nullptr);

            if (handle == INVALID_HANDLE_VALUE) continue;

            HIDD_ATTRIBUTES attrs{};
            attrs.Size = sizeof(attrs);
            if (HidD_GetAttributes(handle, &attrs)) {
                // Check for Acer
                if (attrs.VendorID == 0x04D0 || attrs.VendorID == 0x0764) {
                    PHIDP_PREPARSED_DATA preparsed = nullptr;
                    if (HidD_GetPreparsedData(handle, &preparsed)) {
                        HIDP_CAPS caps{};
                        if (HidP_GetCaps(preparsed, &caps) == HIDP_STATUS_SUCCESS) {
                            if (caps.UsagePage == 0x01 && caps.Usage == 0x06) {
                                KeyboardDevice device;
                                device.devicePath = detail->DevicePath;
                                device.hardwareId = "HID\\VID_" + std::to_string(attrs.VendorID) + "&PID_" + std::to_string(attrs.ProductID);
                                device.friendlyName = "Acer Nitro Keyboard (HID)";
                                device.manufacturer = "Acer";
                                device.model = "Nitro RGB Keyboard";
                                device.backend = HardwareBackend::AcerHID;
                                device.vendorId = attrs.VendorID;
                                device.productId = attrs.ProductID;
                                device.version = attrs.VersionNumber;
                                device.isConnected = true;
                                devices.push_back(device);
                            }
                        }
                        HidD_FreePreparsedData(preparsed);
                    }
                }
            }

            CloseHandle(handle);
        }

        SetupDiDestroyDeviceInfoList(devInfo);
        return devices;
    }

    std::vector<KeyboardDevice> EnumerateViaEC() {
        std::vector<KeyboardDevice> devices;

        // Check if running on Acer hardware via SMBIOS
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"HARDWARE\\DESCRIPTION\\System\\BIOS",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t manufacturer[256];
            DWORD size = sizeof(manufacturer);
            if (RegQueryValueExW(hKey, L"SystemManufacturer", nullptr, nullptr,
                reinterpret_cast<LPBYTE>(manufacturer), &size) == ERROR_SUCCESS) {
                std::wstring mfg(manufacturer);
                if (mfg.find(L"Acer") != std::wstring::npos) {
                    KeyboardDevice device;
                    device.devicePath = "EC\\ACER_KEYBOARD";
                    device.hardwareId = "ACPI\\ACER_KEYBOARD";
                    device.friendlyName = "Acer Nitro Keyboard (EC)";
                    device.manufacturer = "Acer";
                    device.model = "Nitro RGB Keyboard";
                    device.backend = HardwareBackend::AcerEC;
                    device.isConnected = true;
                    devices.push_back(device);
                }
            }
            RegCloseKey(hKey);
        }

        return devices;
    }

    void DetectCapabilities() {
        capabilities_ = KeyboardCapabilities{};
        capabilities_.deviceId = connectedDevice_.hardwareId;
        capabilities_.modelName = connectedDevice_.model;
        capabilities_.hardwareBackend = HardwareBackendToString(connectedDevice_.backend);

        // Default assumptions for Acer Nitro
        capabilities_.zoneCount = 4;  // Typical: left, center, right, extra
        capabilities_.keyCount = 104; // Full size
        capabilities_.supportsPerKey = false;  // Most Nitro models are zone-based
        capabilities_.supportsMultiZone = true;
        capabilities_.supportsBrightness = true;
        capabilities_.minBrightness = 0;
        capabilities_.maxBrightness = 255;

        // Populate zones
        capabilities_.zones.clear();
        const char* zoneNames[] = {"Left", "Center", "Right", "Function"};
        for (uint32_t i = 0; i < capabilities_.zoneCount; ++i) {
            Core::KeyboardZone zone;
            zone.index = i;
            zone.name = zoneNames[i];
            zone.keyCount = 25; // Approximate
            zone.isControllable = true;
            zone.currentColor = {0, 0, 0};
            zone.targetColor = {0, 0, 0};
            capabilities_.zones.push_back(zone);
        }

        status_.currentZoneColors.resize(capabilities_.zoneCount, {0, 0, 0});
    }

    void PollLoop() {
        while (!stopPolling_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(pollIntervalMs_));

            if (stopPolling_) break;

            // Update status
            KeyboardStatus newStatus = GetStatusInternal();
            {
                std::lock_guard<std::mutex> lock(mutex_);
                status_ = newStatus;
            }

            if (statusCallback_) {
                statusCallback_(newStatus);
            }
        }
    }

    KeyboardStatus GetStatusInternal() const {
        KeyboardStatus status = status_;
        status.isConnected = connected_;
        status.isBusy = false; // Would need actual query

        if (wmiInitialized_ && wmiClass_) {
            // Query WMI for current state
            // This is simplified - actual implementation would use ExecMethod
        }

        return status;
    }

    // EC Command implementations (require kernel driver)
    HRESULT ECSetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs, CommandCallback callback) {
        if (!ecAccessAvailable_) {
            // Try WMI
            return WMISetZoneColor(zoneIndex, color, transitionMs, callback);
        }

        // EC register write sequence
        // This is model-specific and requires kernel driver
        return E_NOTIMPL;
    }

    HRESULT ECSetAllZones(const Core::ColorRGB& color, uint32_t transitionMs, CommandCallback callback) {
        if (!ecAccessAvailable_) {
            return WMISetAllZones(color, transitionMs, callback);
        }
        return E_NOTIMPL;
    }

    HRESULT ECSetPerKeyColors(const std::vector<Core::ColorRGB>& colors, CommandCallback callback) {
        if (!ecAccessAvailable_) {
            return HIDSetPerKeyColors(colors, callback);
        }
        return E_NOTIMPL;
    }

    HRESULT ECSetBrightness(uint8_t brightness, CommandCallback callback) {
        if (!ecAccessAvailable_) {
            return WMISetBrightness(brightness, callback);
        }
        return E_NOTIMPL;
    }

    HRESULT ECSetMode(uint8_t mode, CommandCallback callback) {
        if (!ecAccessAvailable_) {
            return WMISetMode(mode, callback);
        }
        return E_NOTIMPL;
    }

    HRESULT ECSaveToDevice(CommandCallback callback) {
        return S_OK; // No-op for now
    }

    HRESULT ECGetStatus(CommandCallback callback) {
        return S_OK;
    }

    // WMI implementations
    HRESULT WMISetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs, CommandCallback callback) {
        if (!wmiInitialized_ || !wmiServices_) return E_FAIL;

        // WMI method call would go here
        // Example: wmiServices_->ExecMethod(...)
        return E_NOTIMPL;
    }

    HRESULT WMISetAllZones(const Core::ColorRGB& color, uint32_t transitionMs, CommandCallback callback) {
        if (!wmiInitialized_ || !wmiServices_) return E_FAIL;
        return E_NOTIMPL;
    }

    HRESULT WMISetBrightness(uint8_t brightness, CommandCallback callback) {
        if (!wmiInitialized_ || !wmiServices_) return E_FAIL;
        return E_NOTIMPL;
    }

    HRESULT WMISetMode(uint8_t mode, CommandCallback callback) {
        if (!wmiInitialized_ || !wmiServices_) return E_FAIL;
        return E_NOTIMPL;
    }

    // HID implementations
    HRESULT HIDSetPerKeyColors(const std::vector<Core::ColorRGB>& colors, CommandCallback callback) {
        if (hidHandle_ == INVALID_HANDLE_VALUE) return E_FAIL;

        // Build HID report for per-key RGB
        // This is device-specific
        return E_NOTIMPL;
    }
};

// Factory
std::unique_ptr<IKeyboardBackend> CreateAcerECBackend() {
    return std::make_unique<AcerECBackend>();
}

} // namespace NitroLight::Keyboard
