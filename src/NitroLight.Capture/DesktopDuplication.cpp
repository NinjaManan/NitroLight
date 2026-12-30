#include "ScreenCapture.hpp"
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <string>
#include <optional>
#include <windows.h>

using Microsoft::WRL::ComPtr;

namespace NitroLight::Capture {

// String conversion helpers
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

// Desktop Duplication implementation
class DesktopDuplicationEngine final : public IScreenCapture {
public:
    DesktopDuplicationEngine() = default;
    ~DesktopDuplicationEngine() {
        Stop();
    }

    HRESULT Initialize(const CaptureConfig& config) override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (initialized_) {
            return E_ILLEGAL_STATE_CHANGE;
        }

        config_ = config;

        // Create D3D device
        HRESULT hr = CreateD3DDevice(d3dDevice_, d3dContext_, &featureLevel_);
        if (FAILED(hr)) {
            return hr;
        }

        // Create DXGI factory
        hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&dxgiFactory_));
        if (FAILED(hr)) {
            return hr;
        }

        // Enumerate monitors
        monitors_ = EnumerateMonitorsInternal();
        if (monitors_.empty()) {
            return E_FAIL;
        }

        // Select monitor
        if (config_.monitorId != 0) {
            auto it = std::find_if(monitors_.begin(), monitors_.end(),
                [this](const Core::MonitorInfo& m) { return m.id == config_.monitorId; });
            if (it != monitors_.end()) {
                targetMonitor_ = *it;
            } else {
                targetMonitor_ = GetPrimaryMonitorInternal();
            }
        } else {
            targetMonitor_ = GetPrimaryMonitorInternal();
        }

        // Find the DXGI output for the target monitor
        hr = FindOutputForMonitor(targetMonitor_, targetOutput_);
        if (FAILED(hr)) {
            return hr;
        }

        // Get output description for duplication
        DXGI_OUTPUT_DESC outputDesc;
        targetOutput_->GetDesc(&outputDesc);

        // Get output1/5/6 interface for duplication
        hr = targetOutput_->QueryInterface(IID_PPV_ARGS(&output1_));
        if (FAILED(hr)) {
            return hr;
        }

        initialized_ = true;
        return S_OK;
    }

    HRESULT Start() override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!initialized_ || capturing_) {
            return capturing_ ? S_OK : E_ILLEGAL_STATE_CHANGE;
        }

        // Create duplication interface
        HRESULT hr = output1_->DuplicateOutput(d3dDevice_.Get(), &duplication_);
        if (FAILED(hr)) {
            if (hr == DXGI_ERROR_NOT_CURRENTLY_AVAILABLE) {
                lastError_ = "Desktop duplication not available (another app may be using it)";
            } else {
                lastError_ = "Failed to create duplication interface: 0x" + std::to_string(hr);
            }
            if (errorCallback_) {
                errorCallback_(lastError_, hr);
            }
            return hr;
        }

        // Get output description for frame size
        DXGI_OUTPUT_DESC outputDesc;
        targetOutput_->GetDesc(&outputDesc);
        outputWidth_ = outputDesc.DesktopCoordinates.right - outputDesc.DesktopCoordinates.left;
        outputHeight_ = outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top;

        capturing_ = true;
        stopRequested_ = false;

        // Start capture thread
        captureThread_ = std::thread(&DesktopDuplicationEngine::CaptureLoop, this);

        if (statusCallback_) {
            statusCallback_("Desktop duplication capture started");
        }

        return S_OK;
    }

    HRESULT Stop() override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!capturing_) {
            return S_OK;
        }

        stopRequested_ = true;
        capturing_ = false;

        // Wait for capture thread
        if (captureThread_.joinable()) {
            captureThread_.join();
        }

        // Release duplication
        duplication_.Reset();

        if (statusCallback_) {
            statusCallback_("Desktop duplication capture stopped");
        }

        return S_OK;
    }

    bool IsCapturing() const noexcept override {
        return capturing_;
    }

    void SetFrameCallback(FrameCallback callback) override {
        frameCallback_ = std::move(callback);
    }

    void SetErrorCallback(ErrorCallback callback) override {
        errorCallback_ = std::move(callback);
    }

    void SetStatusCallback(StatusCallback callback) override {
        statusCallback_ = std::move(callback);
    }

    CaptureStats GetStats() const noexcept override {
        CaptureStats stats;
        stats.framesCaptured = framesCaptured_;
        stats.framesDropped = framesDropped_;
        stats.framesProcessed = framesProcessed_;
        stats.averageCaptureTimeMs = avgCaptureTimeMs_;
        stats.averageProcessTimeMs = avgProcessTimeMs_;
        stats.currentFps = currentFps_;
        stats.lastFrameTimestamp = lastFrameTimestamp_;
        stats.activeBackend = CaptureBackend::DesktopDuplication;
        stats.lastError = lastError_;

        std::lock_guard<std::mutex> lock(queueMutex_);
        stats.currentQueueSize = frameQueue_.size();

        return stats;
    }

    std::vector<Core::MonitorInfo> GetMonitors() const override {
        std::lock_guard<std::mutex> lock(mutex_);
        return monitors_;
    }

    HRESULT SetMonitor(uint32_t monitorId) override {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = std::find_if(monitors_.begin(), monitors_.end(),
            [monitorId](const Core::MonitorInfo& m) { return m.id == monitorId; });

        if (it == monitors_.end()) {
            return E_INVALIDARG;
        }

        bool wasCapturing = capturing_;
        if (wasCapturing) {
            Stop();
        }

        targetMonitor_ = *it;
        config_.monitorId = monitorId;

        // Find new output
        HRESULT hr = FindOutputForMonitor(targetMonitor_, targetOutput_);
        if (FAILED(hr)) {
            return hr;
        }

        hr = targetOutput_->QueryInterface(IID_PPV_ARGS(&output1_));
        if (FAILED(hr)) {
            return hr;
        }

        if (wasCapturing) {
            return Start();
        }

        return S_OK;
    }

    HRESULT UpdateConfig(const CaptureConfig& config) override {
        std::lock_guard<std::mutex> lock(mutex_);

        bool restartNeeded = (config.backend != config_.backend) ||
                             (config.monitorId != config_.monitorId);

        config_ = config;

        if (restartNeeded && capturing_) {
            Stop();
            return Start();
        }

        return S_OK;
    }

    CaptureConfig GetConfig() const noexcept override {
        return config_;
    }

private:
    // Monitor enumeration using DXGI
    std::vector<Core::MonitorInfo> EnumerateMonitorsInternal() {
        std::vector<Core::MonitorInfo> monitors;

        if (!dxgiFactory_) return monitors;

        for (uint32_t adapterIndex = 0;; ++adapterIndex) {
            ComPtr<IDXGIAdapter1> adapter;
            HRESULT hr = dxgiFactory_->EnumAdapters1(adapterIndex, &adapter);
            if (hr == DXGI_ERROR_NOT_FOUND) break;
            if (FAILED(hr)) continue;

            DXGI_ADAPTER_DESC1 adapterDesc;
            adapter->GetDesc1(&adapterDesc);

            if (adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;

            for (uint32_t outputIndex = 0;; ++outputIndex) {
                ComPtr<IDXGIOutput> output;
                hr = adapter->EnumOutputs(outputIndex, &output);
                if (hr == DXGI_ERROR_NOT_FOUND) break;
                if (FAILED(hr)) continue;

                DXGI_OUTPUT_DESC outputDesc;
                output->GetDesc(&outputDesc);

                // Check if output is attached to desktop
                if (!(outputDesc.AttachedToDesktop)) continue;

                Core::MonitorInfo monitor;
                monitor.id = static_cast<uint32_t>(monitors.size()) + 1;
                monitor.name = std::wstring(outputDesc.DeviceName, 32);
                monitor.deviceName = std::wstring(outputDesc.DeviceName, 32);
                monitor.x = outputDesc.DesktopCoordinates.left;
                monitor.y = outputDesc.DesktopCoordinates.top;
                monitor.width = static_cast<uint32_t>(outputDesc.DesktopCoordinates.right - outputDesc.DesktopCoordinates.left);
                monitor.height = static_cast<uint32_t>(outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top);
                monitor.isPrimary = (outputDesc.DesktopCoordinates.left == 0 && outputDesc.DesktopCoordinates.top == 0);
                monitor.refreshRate = 60;

                monitors.push_back(monitor);
            }
        }

        // If no monitors found via DXGI, fallback to primary
        if (monitors.empty()) {
            monitors.push_back(GetPrimaryMonitorInternal());
        }

        return monitors;
    }

    Core::MonitorInfo GetPrimaryMonitorInternal() {
        Core::MonitorInfo monitor;
        monitor.id = 1;
        monitor.name = L"Primary Monitor";
        monitor.deviceName = L"DISPLAY1";
        monitor.x = 0;
        monitor.y = 0;

        HMONITOR hMon = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFOEX mi{};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfo(hMon, &mi)) {
            monitor.width = mi.rcMonitor.right - mi.rcMonitor.left;
            monitor.height = mi.rcMonitor.bottom - mi.rcMonitor.top;
            monitor.x = mi.rcMonitor.left;
            monitor.y = mi.rcMonitor.top;
            monitor.name = StringToWString(mi.szDevice);
            monitor.deviceName = monitor.name;
            monitor.isPrimary = true;
        } else {
            monitor.width = GetSystemMetrics(SM_CXSCREEN);
            monitor.height = GetSystemMetrics(SM_CYSCREEN);
        }

        return monitor;
    }

    // Find DXGI output for a monitor
    HRESULT FindOutputForMonitor(const Core::MonitorInfo& monitor, ComPtr<IDXGIOutput>& output) {
        if (!dxgiFactory_) return E_FAIL;

        for (uint32_t adapterIndex = 0;; ++adapterIndex) {
            ComPtr<IDXGIAdapter1> adapter;
            HRESULT hr = dxgiFactory_->EnumAdapters1(adapterIndex, &adapter);
            if (hr == DXGI_ERROR_NOT_FOUND) break;
            if (FAILED(hr)) continue;

            for (uint32_t outputIndex = 0;; ++outputIndex) {
                ComPtr<IDXGIOutput> out;
                hr = adapter->EnumOutputs(outputIndex, &out);
                if (hr == DXGI_ERROR_NOT_FOUND) break;
                if (FAILED(hr)) continue;

                DXGI_OUTPUT_DESC desc;
                out->GetDesc(&desc);

                if (desc.DesktopCoordinates.left == monitor.x &&
                    desc.DesktopCoordinates.top == monitor.y &&
                    (desc.DesktopCoordinates.right - desc.DesktopCoordinates.left) == static_cast<LONG>(monitor.width) &&
                    (desc.DesktopCoordinates.bottom - desc.DesktopCoordinates.top) == static_cast<LONG>(monitor.height)) {
                    output = out;
                    return S_OK;
                }
            }
        }

        return E_FAIL;
    }

    // Main capture loop
    void CaptureLoop() {
        using namespace std::chrono;

        auto lastFpsTime = high_resolution_clock::now();
        uint64_t frameCountSinceFps = 0;

        DXGI_OUTDUPL_FRAME_INFO frameInfo{};
        ComPtr<IDXGIResource> desktopResource;
        ComPtr<ID3D11Texture2D> acquiredTexture;

        while (!stopRequested_) {
            // Release previous frame
            if (acquiredTexture) {
                duplication_->ReleaseFrame();
                acquiredTexture.Reset();
                desktopResource.Reset();
            }

            // Acquire next frame
            HRESULT hr = duplication_->AcquireNextFrame(
                100,  // Timeout in ms
                &frameInfo,
                &desktopResource
            );

            if (hr == DXGI_ERROR_WAIT_TIMEOUT) {
                continue;
            }

            if (hr == DXGI_ERROR_ACCESS_LOST || hr == DXGI_ERROR_DEVICE_REMOVED) {
                // Desktop duplication lost, try to reacquire
                HandleDuplicationLost();
                continue;
            }

            if (FAILED(hr)) {
                if (errorCallback_) {
                    errorCallback_("AcquireNextFrame failed", hr);
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            // Check if frame is new
            if (frameInfo.LastPresentTime.QuadPart == 0) {
                // No new frame, release and continue
                duplication_->ReleaseFrame();
                continue;
            }

            framesCaptured_++;
            lastFrameTimestamp_ = frameInfo.LastPresentTime.QuadPart;
            frameCountSinceFps++;

            auto captureStart = high_resolution_clock::now();

            // Get the texture
            hr = desktopResource->QueryInterface(IID_PPV_ARGS(&acquiredTexture));
            if (FAILED(hr) || !acquiredTexture) {
                duplication_->ReleaseFrame();
                continue;
            }

            // Process frame
            ProcessFrame(acquiredTexture.Get(), frameInfo.LastPresentTime.QuadPart);

            auto captureEnd = high_resolution_clock::now();
            double captureMs = duration<double, std::milli>(captureEnd - captureStart).count();
            avgCaptureTimeMs_ = avgCaptureTimeMs_ * 0.9 + captureMs * 0.1;

            // Update FPS
            auto now = high_resolution_clock::now();
            if (duration<double>(now - lastFpsTime).count() >= 1.0) {
                currentFps_ = frameCountSinceFps / duration<double>(now - lastFpsTime).count();
                frameCountSinceFps = 0;
                lastFpsTime = now;
            }
        }
    }

    // Process acquired frame
    void ProcessFrame(ID3D11Texture2D* texture, int64_t timestamp) {
        if (!frameCallback_) return;

        auto processStart = std::chrono::high_resolution_clock::now();

        D3D11_TEXTURE2D_DESC desc;
        texture->GetDesc(&desc);

        // Apply downscale if needed
        uint32_t targetWidth = static_cast<uint32_t>(desc.Width * config_.downscaleFactor);
        uint32_t targetHeight = static_cast<uint32_t>(desc.Height * config_.downscaleFactor);
        targetWidth = std::min(targetWidth, config_.maxWidth);
        targetHeight = std::min(targetHeight, config_.maxHeight);

        ComPtr<ID3D11Texture2D> processTexture = texture;
        if (targetWidth != desc.Width || targetHeight != desc.Height) {
            D3D11_TEXTURE2D_DESC dstDesc = desc;
            dstDesc.Width = targetWidth;
            dstDesc.Height = targetHeight;
            dstDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

            ComPtr<ID3D11Texture2D> downscaledTexture;
            HRESULT hr = d3dDevice_->CreateTexture2D(&dstDesc, nullptr, &downscaledTexture);
            if (SUCCEEDED(hr)) {
                DownsampleFrame(d3dContext_.Get(), texture, downscaledTexture.Get(),
                               desc.Width, desc.Height, targetWidth, targetHeight);
                processTexture = downscaledTexture;
            }
        }

        // Read back to CPU
        std::vector<uint8_t> cpuData;
        uint32_t outWidth, outHeight, outStride;
        HRESULT hr = ReadbackTexture(d3dDevice_.Get(), d3dContext_.Get(),
                                   processTexture.Get(), cpuData, outWidth, outHeight, outStride);
        if (FAILED(hr)) return;

        // Create capture frame
        Core::CaptureFrame captureFrame(outWidth, outHeight);
        captureFrame.data = std::move(cpuData);
        captureFrame.width = outWidth;
        captureFrame.height = outHeight;
        captureFrame.stride = outStride;
        captureFrame.timestamp = static_cast<uint64_t>(timestamp);
        captureFrame.frameNumber = framesCaptured_;
        captureFrame.monitor = targetMonitor_;

        // Call callback
        CapturedFrame cbFrame;
        cbFrame.frame = std::move(captureFrame);
        cbFrame.isNewFrame = true;
        cbFrame.captureLatencyMs = std::chrono::duration<double, std::milli>(
            std::chrono::high_resolution_clock::now() - processStart).count();

        frameCallback_(cbFrame);
        framesProcessed_++;

        auto processEnd = std::chrono::high_resolution_clock::now();
        double processMs = std::chrono::duration<double, std::milli>(processEnd - processStart).count();
        avgProcessTimeMs_ = avgProcessTimeMs_ * 0.9 + processMs * 0.1;
    }

    // Handle duplication lost
    void HandleDuplicationLost() {
        if (statusCallback_) {
            statusCallback_("Desktop duplication lost, attempting recovery...");
        }

        // Release current duplication
        duplication_.Reset();

        // Wait a bit
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        // Try to recreate
        HRESULT hr = output1_->DuplicateOutput(d3dDevice_.Get(), &duplication_);
        if (SUCCEEDED(hr)) {
            if (statusCallback_) {
                statusCallback_("Desktop duplication recovered");
            }
        } else {
            if (errorCallback_) {
                errorCallback_("Failed to recover desktop duplication", hr);
            }
        }
    }

    // Member variables
    mutable std::mutex mutex_;
    CaptureConfig config_;
    bool initialized_ = false;
    bool capturing_ = false;
    bool stopRequested_ = false;

    // D3D resources
    ComPtr<ID3D11Device> d3dDevice_;
    ComPtr<ID3D11DeviceContext> d3dContext_;
    D3D_FEATURE_LEVEL featureLevel_ = D3D_FEATURE_LEVEL_11_0;
    ComPtr<IDXGIFactory6> dxgiFactory_;

    // Desktop Duplication resources
    ComPtr<IDXGIOutput> targetOutput_;
    ComPtr<IDXGIOutput1> output1_;
    ComPtr<IDXGIOutputDuplication> duplication_;

    // Target monitor
    Core::MonitorInfo targetMonitor_;
    std::vector<Core::MonitorInfo> monitors_;
    uint32_t outputWidth_ = 0;
    uint32_t outputHeight_ = 0;

    // Capture thread
    std::thread captureThread_;

    // Callbacks
    FrameCallback frameCallback_;
    ErrorCallback errorCallback_;
    StatusCallback statusCallback_;

    // Statistics
    uint64_t framesCaptured_ = 0;
    uint64_t framesDropped_ = 0;
    uint64_t framesProcessed_ = 0;
    double avgCaptureTimeMs_ = 0.0;
    double avgProcessTimeMs_ = 0.0;
    double currentFps_ = 0.0;
    uint64_t lastFrameTimestamp_ = 0;
    std::string lastError_;

    // Frame queue for async processing
    mutable std::mutex queueMutex_;
    std::queue<CapturedFrame> frameQueue_;
};

// Factory function
std::unique_ptr<IScreenCapture> CreateDesktopDuplicationEngine() {
    return std::make_unique<DesktopDuplicationEngine>();
}

} // namespace NitroLight::Capture