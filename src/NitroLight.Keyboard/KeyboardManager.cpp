#include "KeyboardInterface.hpp"
#include <algorithm>
#include <chrono>
#include <mutex>
#include <thread>

namespace NitroLight::Keyboard {

// Simulation backend for testing
class KeyboardManager::SimulationBackend final : public IKeyboardBackend {
public:
    SimulationBackend() = default;
    ~SimulationBackend() { Disconnect(); }

    HardwareBackend GetBackendType() const noexcept override {
        return HardwareBackend::Simulation;
    }

    std::string GetBackendName() const noexcept override {
        return "Simulation Backend";
    }

    std::string GetBackendVersion() const noexcept override {
        return "1.0.0";
    }

    std::vector<KeyboardDevice> EnumerateDevices() override {
        std::vector<KeyboardDevice> devices;

        KeyboardDevice device;
        device.devicePath = "SIMULATION\\KEYBOARD";
        device.hardwareId = "SIMULATION_KEYBOARD";
        device.friendlyName = "Simulated Acer Nitro Keyboard";
        device.manufacturer = "Acer (Simulated)";
        device.model = "Nitro ANV16S-71 (Sim)";
        device.backend = HardwareBackend::Simulation;
        device.vendorId = 0x04D0;
        device.productId = 0x1234;
        device.version = 1;
        device.isConnected = true;
        devices.push_back(device);

        return devices;
    }

    HRESULT Connect(const KeyboardDevice& device) override {
        std::lock_guard<std::mutex> lock(mutex_);
        if (connected_) return E_ILLEGAL_STATE_CHANGE;

        connectedDevice_ = device;
        connected_ = true;

        capabilities_ = KeyboardCapabilities{};
        capabilities_.deviceId = device.hardwareId;
        capabilities_.modelName = device.model;
        capabilities_.zoneCount = 4;
        capabilities_.keyCount = 104;
        capabilities_.supportsPerKey = true;
        capabilities_.supportsMultiZone = true;
        capabilities_.supportsBrightness = true;
        capabilities_.minBrightness = 0;
        capabilities_.maxBrightness = 255;
        capabilities_.hardwareBackend = "Simulation";

        capabilities_.zones.clear();
        const char* zoneNames[] = {"Left", "Center", "Right", "Function"};
        for (uint32_t i = 0; i < capabilities_.zoneCount; ++i) {
            Core::KeyboardZone zone;
            zone.index = i;
            zone.name = zoneNames[i];
            zone.keyCount = 25;
            zone.isControllable = true;
            zone.currentColor = {0, 0, 0};
            zone.targetColor = {0, 0, 0};
            capabilities_.zones.push_back(zone);
        }

        status_.currentZoneColors.resize(capabilities_.zoneCount, {0, 0, 0});
        status_.isConnected = true;

        return S_OK;
    }

    HRESULT Disconnect() override {
        std::lock_guard<std::mutex> lock(mutex_);
        connected_ = false;
        StopPolling();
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

    HRESULT SendCommand(const RGBCommand& command, CommandCallback callback = nullptr) override {
        std::lock_guard<std::mutex> lock(mutex_);

        CommandResult result;
        result.sequenceId = command.sequenceId;
        result.completedAt = std::chrono::steady_clock::now();
        result.success = true;

        switch (command.type) {
            case RGBCommandType::SetZoneColor:
                if (command.zoneIndex < status_.currentZoneColors.size()) {
                    status_.currentZoneColors[command.zoneIndex] = command.color;
                    capabilities_.zones[command.zoneIndex].currentColor = command.color;
                }
                break;
            case RGBCommandType::SetAllZones:
                for (auto& c : status_.currentZoneColors) c = command.color;
                for (auto& z : capabilities_.zones) z.currentColor = command.color;
                break;
            case RGBCommandType::SetPerKey:
                // Store per-key colors
                break;
            case RGBCommandType::SetBrightness:
                status_.currentBrightness = command.brightness;
                break;
            case RGBCommandType::SetMode:
                status_.currentMode = command.mode;
                break;
            default:
                result.success = false;
                result.error = "Not implemented in simulation";
        }

        status_.commandsSent++;
        if (result.success) status_.commandsSucceeded++;
        else status_.commandsFailed++;
        status_.lastUpdate = std::chrono::steady_clock::now();

        if (callback) callback(result);
        return result.success ? S_OK : E_NOTIMPL;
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
        pollThread_ = std::thread(&SimulationBackend::PollLoop, this);
        return S_OK;
    }

    HRESULT StopPolling() override {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!polling_) return S_OK;
        stopPolling_ = true;
        polling_ = false;
        if (pollThread_.joinable()) pollThread_.join();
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
        return SendCommand(cmd);
    }

    HRESULT SetAllZones(const Core::ColorRGB& color, uint32_t transitionMs = 0) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetAllZones;
        cmd.color = color;
        cmd.transitionMs = transitionMs;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd);
    }

    HRESULT SetPerKeyColors(const std::vector<Core::ColorRGB>& colors) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetPerKey;
        cmd.perKeyColors = colors;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd);
    }

    HRESULT SetBrightness(uint8_t brightness) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetBrightness;
        cmd.brightness = brightness;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd);
    }

    HRESULT SetMode(uint8_t mode, uint32_t speed = 0) override {
        RGBCommand cmd;
        cmd.type = RGBCommandType::SetMode;
        cmd.mode = mode;
        cmd.sequenceId = nextSequenceId_++;
        cmd.timestamp = std::chrono::steady_clock::now();
        return SendCommand(cmd);
    }

    HRESULT SaveToDevice() override { return S_OK; }

    std::string GetDiagnostics() const override {
        std::ostringstream oss;
        oss << "=== Simulation Backend Diagnostics ===\n";
        oss << "Connected: " << (connected_ ? "Yes" : "No") << "\n";
        if (connected_) {
            oss << "Device: " << connectedDevice_.friendlyName << "\n";
            oss << "Zones: " << capabilities_.zoneCount << "\n";
            oss << "Per-key: " << (capabilities_.supportsPerKey ? "Yes" : "No") << "\n";
        }
        oss << "Commands sent: " << status_.commandsSent << "\n";
        oss << "Commands succeeded: " << status_.commandsSucceeded << "\n";
        oss << "Commands failed: " << status_.commandsFailed << "\n";
        return oss.str();
    }

private:
    mutable std::mutex mutex_;
    bool connected_ = false;
    KeyboardDevice connectedDevice_;
    KeyboardCapabilities capabilities_;
    KeyboardStatus status_;
    uint64_t nextSequenceId_ = 1;
    bool polling_ = false;
    bool stopPolling_ = false;
    uint32_t pollIntervalMs_ = 1000;
    std::thread pollThread_;
    StatusCallback statusCallback_;
    DeviceChangeCallback deviceChangeCallback_;

    void PollLoop() {
        while (!stopPolling_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(pollIntervalMs_));
            if (stopPolling_) break;
            if (statusCallback_) statusCallback_(GetStatus());
        }
    }
};

// KeyboardManager implementation
KeyboardManager::KeyboardManager() {
    // Create simulation backend
    simulationBackend_ = std::make_unique<SimulationBackend>();
}

KeyboardManager::~KeyboardManager() {
    Shutdown();
}

HRESULT KeyboardManager::Initialize() {
    std::lock_guard<std::mutex> lock(mutex_);
    return DetectAndCreateBackend();
}

void KeyboardManager::Shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (backend_) {
        backend_->StopPolling();
        backend_->Disconnect();
        backend_.reset();
    }

    activeBackend_ = HardwareBackend::Unknown;
    connectedDevice_ = KeyboardDevice{};
    capabilities_ = KeyboardCapabilities{};
}

std::vector<KeyboardDevice> KeyboardManager::DetectAcerKeyboards() {
    // Use Acer EC backend for detection (stubbed)
    std::vector<KeyboardDevice> devices;
    return devices;
}

HRESULT KeyboardManager::AutoConnect() {
    std::lock_guard<std::mutex> lock(mutex_);

    // First try to detect Acer keyboards (stubbed for now - requires AcerECBackend)
    // auto devices = DetectAcerKeyboards();
    std::vector<KeyboardDevice> devices;

    if (!devices.empty()) {
        // Prefer EC backend, then WMI, then HID
        std::sort(devices.begin(), devices.end(),
            [](const KeyboardDevice& a, const KeyboardDevice& b) {
                int rankA = (a.backend == HardwareBackend::AcerEC) ? 0 :
                           (a.backend == HardwareBackend::AcerWMI) ? 1 :
                           (a.backend == HardwareBackend::AcerHID) ? 2 : 3;
                int rankB = (b.backend == HardwareBackend::AcerEC) ? 0 :
                           (b.backend == HardwareBackend::AcerWMI) ? 1 :
                           (b.backend == HardwareBackend::AcerHID) ? 2 : 3;
                return rankA < rankB;
            });

        return Connect(devices[0]);
    }

    // No Acer keyboard found, try simulation if enabled
    if (simulationMode_) {
        KeyboardDevice simDevice;
        simDevice.devicePath = "SIMULATION\\KEYBOARD";
        simDevice.hardwareId = "SIMULATION_KEYBOARD";
        simDevice.friendlyName = "Simulated Keyboard";
        simDevice.manufacturer = "Simulation";
        simDevice.model = "Virtual RGB Keyboard";
        simDevice.backend = HardwareBackend::Simulation;
        return Connect(simDevice);
    }

    return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
}

HRESULT KeyboardManager::Connect(const KeyboardDevice& device) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Disconnect existing
    if (backend_) {
        backend_->StopPolling();
        backend_->Disconnect();
    }

    // Determine backend type
    HardwareBackend backendType = DetectBestBackend(device);
    if (backendType == HardwareBackend::Unknown) {
        return E_NOTIMPL;
    }

    // Create backend
    backend_ = CreateBackend(backendType);
    if (!backend_) {
        return E_FAIL;
    }

    // Connect
    HRESULT hr = backend_->Connect(device);
    if (FAILED(hr)) {
        backend_.reset();
        return hr;
    }

    activeBackend_ = backendType;
    connectedDevice_ = device;
    capabilities_ = backend_->GetCapabilities();

    // Set callbacks
    backend_->SetStatusCallback([this](const KeyboardStatus& status) {
        std::lock_guard<std::mutex> lock(mutex_);
        status_ = status;
        if (statusCallback_) statusCallback_(status);
    });

    backend_->SetDeviceChangeCallback([this](const KeyboardDevice& dev, bool connected) {
        if (deviceChangeCallback_) deviceChangeCallback_(dev, connected);
    });

    // Start polling
    backend_->StartPolling(1000);

    return S_OK;
}

HRESULT KeyboardManager::Disconnect() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (backend_) {
        backend_->StopPolling();
        backend_->Disconnect();
        backend_.reset();
    }

    activeBackend_ = HardwareBackend::Unknown;
    connectedDevice_ = KeyboardDevice{};
    capabilities_ = KeyboardCapabilities{};
    status_ = KeyboardStatus{};

    return S_OK;
}

bool KeyboardManager::IsConnected() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return backend_ && backend_->IsConnected();
}

KeyboardDevice KeyboardManager::GetConnectedDevice() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return connectedDevice_;
}

KeyboardCapabilities KeyboardManager::GetCapabilities() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return capabilities_;
}

HRESULT KeyboardManager::SetZoneColor(uint32_t zoneIndex, const Core::ColorRGB& color, uint32_t transitionMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;
    return backend_->SetZoneColor(zoneIndex, color, transitionMs);
}

HRESULT KeyboardManager::SetAllZones(const Core::ColorRGB& color, uint32_t transitionMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;
    return backend_->SetAllZones(color, transitionMs);
}

HRESULT KeyboardManager::SetPerKeyColors(const std::vector<Core::ColorRGB>& colors) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;
    return backend_->SetPerKeyColors(colors);
}

HRESULT KeyboardManager::SetBrightness(uint8_t brightness) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;
    return backend_->SetBrightness(brightness);
}

HRESULT KeyboardManager::SetMode(uint8_t mode, uint32_t speed) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;
    return backend_->SetMode(mode, speed);
}

HRESULT KeyboardManager::ApplySpatialColors(const Core::SpatialColorGrid& grid) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;

    // Map grid colors to keyboard zones
    if (capabilities_.supportsMultiZone && capabilities_.zoneCount > 0) {
        uint32_t gridW = grid.gridWidth;
        uint32_t gridH = grid.gridHeight;
        uint32_t zones = capabilities_.zoneCount;

        // Simple mapping: divide keyboard zones across grid
        for (uint32_t z = 0; z < zones; ++z) {
            // Map zone to grid position
            float zonePos = static_cast<float>(z) / std::max(1u, zones - 1);
            uint32_t gx = static_cast<uint32_t>(zonePos * (gridW - 1));
            uint32_t gy = gridH > 1 ? (z >= zones / 2 ? 1 : 0) : 0;

            Core::ColorRGB color = grid.At(gx, gy);
            HRESULT hr = backend_->SetZoneColor(z, color, 100);
            if (FAILED(hr)) return hr;
        }
        return S_OK;
    }

    // Single zone - use dominant color (center of grid)
    Core::ColorRGB color = grid.At(grid.gridWidth / 2, grid.gridHeight / 2);
    return backend_->SetAllZones(color, 100);
}

HRESULT KeyboardManager::ApplyColor(const Core::ColorRGB& color, uint32_t transitionMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!backend_) return E_ILLEGAL_STATE_CHANGE;

    if (capabilities_.supportsMultiZone && capabilities_.zoneCount > 1) {
        // Apply to all zones
        return backend_->SetAllZones(color, transitionMs);
    } else {
        // Single zone
        return backend_->SetZoneColor(0, color, transitionMs);
    }
}

KeyboardStatus KeyboardManager::GetStatus() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (backend_) {
        return backend_->GetStatus();
    }
    return status_;
}

void KeyboardManager::SetCommandCallback(CommandCallback callback) {
    commandCallback_ = std::move(callback);
}

void KeyboardManager::SetStatusCallback(StatusCallback callback) {
    statusCallback_ = std::move(callback);
}

void KeyboardManager::SetDeviceChangeCallback(DeviceChangeCallback callback) {
    deviceChangeCallback_ = std::move(callback);
}

HardwareBackend KeyboardManager::GetActiveBackend() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return activeBackend_;
}

std::string KeyboardManager::GetDiagnostics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (backend_) {
        return backend_->GetDiagnostics();
    }
    return "No backend active";
}

void KeyboardManager::EnableSimulationMode(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    simulationMode_ = enable;
}

bool KeyboardManager::IsSimulationMode() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return simulationMode_;
}

HRESULT KeyboardManager::DetectAndCreateBackend() {
    // Auto-detect on initialization
    return AutoConnect();
}

std::unique_ptr<IKeyboardBackend> KeyboardManager::CreateBackend(HardwareBackend type) {
    switch (type) {
        case HardwareBackend::AcerEC:
        case HardwareBackend::AcerWMI:
        case HardwareBackend::AcerHID:
            // Not implemented yet - requires kernel driver or WMI access
            return nullptr;
        case HardwareBackend::Simulation:
            return std::make_unique<SimulationBackend>();
        default:
            return nullptr;
    }
}

HardwareBackend KeyboardManager::DetectBestBackend(const KeyboardDevice& device) {
    // Prefer the backend the device was detected with
    return device.backend;
}

// Factory
std::unique_ptr<KeyboardManager> CreateKeyboardManager() {
    return std::make_unique<KeyboardManager>();
}

} // namespace NitroLight::Keyboard