#include "ScreenCapture.hpp"
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/base.h>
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
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>

using Microsoft::WRL::ComPtr;

// WinRT namespace aliases at global scope
namespace WinRT = winrt;
namespace WGC = winrt::Windows::Graphics::Capture;
namespace WGDX = winrt::Windows::Graphics::DirectX::Direct3D11;
namespace WF = winrt::Windows::Foundation;
namespace WG = winrt::Windows::Graphics;
namespace WGDX11 = winrt::Windows::Graphics::DirectX;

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

inline std::string HStringToString(const WinRT::hstring& hstr) {
    if (hstr.empty()) return "";
    return WStringToString(hstr.c_str());
}

// Helper to create WinRT Direct3D11 device from DXGI device
inline WGDX::IDirect3DDevice CreateWinRTDeviceFromDXGIDevice(IDXGIDevice* dxgiDevice) {
    WinRT::com_ptr<::IInspectable> inspectable;
    HRESULT hr = ::CreateDirect3D11DeviceFromDXGIDevice(dxgiDevice, inspectable.put());
    if (FAILED(hr)) return nullptr;
    return inspectable.as<WGDX::IDirect3DDevice>();
}

// Graphics Capture implementation
class GraphicsCaptureEngine final : public IScreenCapture {
public:
    GraphicsCaptureEngine() = default;
    ~GraphicsCaptureEngine() {
        Stop();
    }

    HRESULT Initialize(const CaptureConfig& config) override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (initialized_) {
            return E_ILLEGAL_STATE_CHANGE;
        }

        config_ = config;

        // Initialize WinRT
        try {
            WinRT::init_apartment(WinRT::apartment_type::single_threaded);
        } catch (...) {
            return E_FAIL;
        }

        // Create D3D device
        HRESULT hr = CreateD3DDevice(d3dDevice_, d3dContext_, &featureLevel_);
        if (FAILED(hr)) {
            return hr;
        }

        // Create WinRT Direct3D device for Graphics Capture interop
        ComPtr<IDXGIDevice> dxgiDevice;
        hr = d3dDevice_.As(&dxgiDevice);
        if (SUCCEEDED(hr)) {
            winrtDevice_ = CreateWinRTDeviceFromDXGIDevice(dxgiDevice.Get());
        }
        if (!winrtDevice_) {
            return E_FAIL;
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

        initialized_ = true;
        return S_OK;
    }

    HRESULT Start() override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!initialized_ || capturing_) {
            return capturing_ ? S_OK : E_ILLEGAL_STATE_CHANGE;
        }

        // Create capture item for the monitor
        try {
            captureItem_ = CreateCaptureItemForMonitor(targetMonitor_);
            if (!captureItem_) {
                return E_FAIL;
            }

            // Create frame pool
            WGDX11::DirectXPixelFormat pixelFormat = WGDX11::DirectXPixelFormat::B8G8R8A8UIntNormalized;
            UINT32 width = static_cast<UINT32>(targetMonitor_.width);
            UINT32 height = static_cast<UINT32>(targetMonitor_.height);

            framePool_ = WGC::Direct3D11CaptureFramePool::Create(
                winrtDevice_,
                pixelFormat,
                2,  // Number of frames in pool
                WG::SizeInt32{ static_cast<int32_t>(width), static_cast<int32_t>(height) }
            );

            if (!framePool_) {
                return E_FAIL;
            }

            // Subscribe to frame arrived event
            frameArrivedToken_ = framePool_.FrameArrived({ this, &GraphicsCaptureEngine::OnFrameArrived });

            // Create capture session
            session_ = framePool_.CreateCaptureSession(captureItem_);
            if (!session_) {
                return E_FAIL;
            }

            // Start capture
            session_.StartCapture();

            capturing_ = true;
            stopRequested_ = false;

            // Start processing thread
            processThread_ = std::thread(&GraphicsCaptureEngine::ProcessLoop, this);

            if (statusCallback_) {
                statusCallback_("Graphics capture started");
            }

            return S_OK;
        } catch (const WinRT::hresult_error& e) {
            lastError_ = HStringToString(e.message());
            if (errorCallback_) {
                errorCallback_(lastError_, e.code());
            }
            return e.code();
        } catch (...) {
            lastError_ = "Unknown error starting capture";
            return E_FAIL;
        }
    }

    HRESULT Stop() override {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!capturing_) {
            return S_OK;
        }

        stopRequested_ = true;
        capturing_ = false;

        // Stop session
        if (session_) {
            try {
                session_.Close();
            } catch (...) {}
            session_ = nullptr;
        }

        // Unsubscribe from frame events
        if (framePool_ && frameArrivedToken_.value != 0) {
            try {
                framePool_.FrameArrived(frameArrivedToken_);
            } catch (...) {}
            frameArrivedToken_ = {};
        }

        // Wait for processing thread
        if (processThread_.joinable()) {
            processThread_.join();
        }

        framePool_ = nullptr;
        captureItem_ = nullptr;

        if (statusCallback_) {
            statusCallback_("Graphics capture stopped");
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
        stats.activeBackend = CaptureBackend::GraphicsCapture;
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
    // Monitor enumeration
    std::vector<Core::MonitorInfo> EnumerateMonitorsInternal() {
        std::vector<Core::MonitorInfo> monitors;

        try {
            ComPtr<IDXGIFactory6> factory;
            HRESULT hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
            if (FAILED(hr)) return monitors;

            for (uint32_t adapterIndex = 0;; ++adapterIndex) {
                ComPtr<IDXGIAdapter1> adapter;
                hr = factory->EnumAdapters1(adapterIndex, &adapter);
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

                    Core::MonitorInfo monitor;
                    monitor.id = static_cast<uint32_t>(monitors.size()) + 1;
                    std::wstring deviceName(outputDesc.DeviceName, 32);
                    monitor.name = deviceName;
                    monitor.deviceName = deviceName;
                    monitor.x = outputDesc.DesktopCoordinates.left;
                    monitor.y = outputDesc.DesktopCoordinates.top;
                    monitor.width = static_cast<uint32_t>(outputDesc.DesktopCoordinates.right - outputDesc.DesktopCoordinates.left);
                    monitor.height = static_cast<uint32_t>(outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top);
                    monitor.isPrimary = (outputDesc.DesktopCoordinates.left == 0 && outputDesc.DesktopCoordinates.top == 0);
                    monitor.refreshRate = 60; // Default, could query more precisely

                    monitors.push_back(monitor);
                }
            }
        } catch (...) {
            // Fallback to primary monitor only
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

        // Get actual primary monitor resolution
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

    // Create capture item for a monitor
    WGC::GraphicsCaptureItem CreateCaptureItemForMonitor(const Core::MonitorInfo& monitor) {
        try {
            // Try to get capture item from display monitor
            auto interop = WinRT::get_activation_factory<WGC::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
            WGC::GraphicsCaptureItem item{ nullptr };
            HRESULT hr = interop->CreateForMonitor(
                MonitorFromPoint({static_cast<LONG>(monitor.x), static_cast<LONG>(monitor.y)}, MONITOR_DEFAULTTONEAREST),
                WinRT::guid_of<WGC::GraphicsCaptureItem>(),
                WinRT::put_abi(item)
            );
            if (SUCCEEDED(hr)) {
                return item;
            }
        } catch (...) {}

        return nullptr;
    }

    // Frame arrived handler
    void OnFrameArrived(WGC::Direct3D11CaptureFramePool const& sender, WF::IInspectable const& args) {
        auto frame = sender.TryGetNextFrame();
        if (!frame) return;

        auto timestamp = std::chrono::high_resolution_clock::now().time_since_epoch().count();

        // Queue frame for processing
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            if (frameQueue_.size() >= maxQueueSize_) {
                framesDropped_++;
                return;
            }
            frameQueue_.push({frame, timestamp});
        }
        queueCondition_.notify_one();
    }

    // Processing loop
    void ProcessLoop() {
        using namespace std::chrono;

        auto lastFpsTime = high_resolution_clock::now();
        uint64_t frameCountSinceFps = 0;

        while (!stopRequested_) {
            WGC::Direct3D11CaptureFrame frame{ nullptr };
            int64_t frameTimestamp = 0;

            {
                std::unique_lock<std::mutex> lock(queueMutex_);
                if (frameQueue_.empty()) {
                    if (queueCondition_.wait_for(lock, std::chrono::milliseconds(100), [this] { return stopRequested_ || !frameQueue_.empty(); })) {
                        if (stopRequested_) break;
                    } else {
                        continue;
                    }
                }

                auto& queued = frameQueue_.front();
                frame = queued.first;
                frameTimestamp = queued.second;
                frameQueue_.pop();
            }

            if (!frame) continue;

            auto captureStart = high_resolution_clock::now();
            framesCaptured_++;
            lastFrameTimestamp_ = frameTimestamp;
            frameTimestamp_ = frameTimestamp;
            frameCountSinceFps++;

            // Process frame
            ProcessFrame(frame);

            auto captureEnd = high_resolution_clock::now();
            double captureMs = duration<double, std::milli>(captureEnd - captureStart).count();

            // Update running averages
            avgCaptureTimeMs_ = avgCaptureTimeMs_ * 0.9 + captureMs * 0.1;

            // Update FPS counter
            auto now = high_resolution_clock::now();
            if (duration<double>(now - lastFpsTime).count() >= 1.0) {
                currentFps_ = frameCountSinceFps / duration<double>(now - lastFpsTime).count();
                frameCountSinceFps = 0;
                lastFpsTime = now;
            }
        }
    }

    // Process individual frame
    void ProcessFrame(WGC::Direct3D11CaptureFrame frame) {
        if (!frameCallback_) return;

        auto processStart = std::chrono::high_resolution_clock::now();

        try {
            // Get the Direct3D surface
            auto surface = frame.Surface();
            if (!surface) return;

            // Get D3D11 texture from WinRT surface
            ComPtr<ID3D11Texture2D> texture;
            {
                auto dxgiInterface = surface.as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
                HRESULT hr = dxgiInterface->GetInterface(IID_PPV_ARGS(&texture));
                if (FAILED(hr) || !texture) return;
            }

            // Get texture description
            D3D11_TEXTURE2D_DESC desc;
            texture->GetDesc(&desc);

            // Apply downscale if needed
            uint32_t targetWidth = static_cast<uint32_t>(desc.Width * config_.downscaleFactor);
            uint32_t targetHeight = static_cast<uint32_t>(desc.Height * config_.downscaleFactor);
            targetWidth = std::min(targetWidth, config_.maxWidth);
            targetHeight = std::min(targetHeight, config_.maxHeight);

            ComPtr<ID3D11Texture2D> processTexture = texture;
            if (targetWidth != desc.Width || targetHeight != desc.Height) {
                // Create downscaled texture
                D3D11_TEXTURE2D_DESC dstDesc = desc;
                dstDesc.Width = targetWidth;
                dstDesc.Height = targetHeight;
                dstDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

                ComPtr<ID3D11Texture2D> downscaledTexture;
                HRESULT hr = d3dDevice_->CreateTexture2D(&dstDesc, nullptr, &downscaledTexture);
                if (SUCCEEDED(hr)) {
                    DownsampleFrame(d3dContext_.Get(), texture.Get(), downscaledTexture.Get(),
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
            captureFrame.timestamp = static_cast<uint64_t>(frameTimestamp_);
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

        } catch (...) {
            // Silently ignore processing errors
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
    WGDX::IDirect3DDevice winrtDevice_{ nullptr };

    // Graphics Capture resources
    WGC::GraphicsCaptureItem captureItem_{ nullptr };
    WGC::Direct3D11CaptureFramePool framePool_{ nullptr };
    WGC::GraphicsCaptureSession session_{ nullptr };
    WinRT::event_token frameArrivedToken_{ 0 };

    // Target monitor
    Core::MonitorInfo targetMonitor_;
    std::vector<Core::MonitorInfo> monitors_;

    // Processing thread
    std::thread processThread_;
    mutable std::mutex queueMutex_;
    std::condition_variable queueCondition_;
    std::queue<std::pair<WGC::Direct3D11CaptureFrame, int64_t>> frameQueue_;
    const size_t maxQueueSize_ = 4;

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
    int64_t frameTimestamp_ = 0;
    std::string lastError_;
};

// Factory function
std::unique_ptr<IScreenCapture> CreateGraphicsCaptureEngine() {
    return std::make_unique<GraphicsCaptureEngine>();
}

} // namespace NitroLight::Capture