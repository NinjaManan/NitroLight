#pragma once

#include <NitroLight.Core.hpp>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <windows.graphics.capture.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <wrl/client.h>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <optional>

namespace NitroLight::Capture {

using Microsoft::WRL::ComPtr;

// Forward declarations
class ScreenCaptureEngine;
class GraphicsCaptureItem;
class CaptureSession;

// Capture API backend types
enum class CaptureBackend : uint8_t {
    Auto = 0,           // Automatically select best available
    GraphicsCapture = 1, // Windows.Graphics.Capture API (WinRT)
    DesktopDuplication = 2, // DXGI Desktop Duplication API
    BitBlt = 3          // Legacy GDI fallback (not recommended)
};

inline const char* CaptureBackendToString(CaptureBackend backend) {
    switch (backend) {
        case CaptureBackend::Auto: return "Auto";
        case CaptureBackend::GraphicsCapture: return "Windows.Graphics.Capture";
        case CaptureBackend::DesktopDuplication: return "DXGI Desktop Duplication";
        case CaptureBackend::BitBlt: return "GDI BitBlt";
    }
    return "Unknown";
}

// Capture configuration
struct CaptureConfig {
    CaptureBackend backend = CaptureBackend::Auto;
    uint32_t targetFps = 30;
    uint32_t maxWidth = 1920;
    uint32_t maxHeight = 1080;
    bool allowHDR = true;
    bool captureCursor = false;
    bool preferHardwareAcceleration = true;
    uint32_t monitorId = 0;  // 0 = primary
    float downscaleFactor = 1.0f;  // 1.0 = native, 0.5 = half resolution
};

// Capture statistics
struct CaptureStats {
    uint64_t framesCaptured = 0;
    uint64_t framesDropped = 0;
    uint64_t framesProcessed = 0;
    double averageCaptureTimeMs = 0.0;
    double averageProcessTimeMs = 0.0;
    double currentFps = 0.0;
    uint64_t lastFrameTimestamp = 0;
    size_t currentQueueSize = 0;
    CaptureBackend activeBackend = CaptureBackend::Auto;
    std::string lastError;
};

// Frame callback with metadata
struct CapturedFrame {
    Core::CaptureFrame frame;
    bool isNewFrame = true;  // false if duplicate/skipped
    double captureLatencyMs = 0.0;
};

using FrameCallback = std::function<void(const CapturedFrame&)>;
using ErrorCallback = std::function<void(const std::string&, HRESULT)>;
using StatusCallback = std::function<void(const std::string&)>;

// Screen capture engine interface
class IScreenCapture {
public:
    virtual ~IScreenCapture() = default;

    // Initialize the capture engine
    virtual HRESULT Initialize(const CaptureConfig& config) = 0;

    // Start capturing
    virtual HRESULT Start() = 0;

    // Stop capturing
    virtual HRESULT Stop() = 0;

    // Check if capturing
    virtual bool IsCapturing() const noexcept = 0;

    // Set frame callback
    virtual void SetFrameCallback(FrameCallback callback) = 0;

    // Set error callback
    virtual void SetErrorCallback(ErrorCallback callback) = 0;

    // Set status callback
    virtual void SetStatusCallback(StatusCallback callback) = 0;

    // Get current statistics
    virtual CaptureStats GetStats() const noexcept = 0;

    // Get available monitors
    virtual std::vector<Core::MonitorInfo> GetMonitors() const = 0;

    // Change target monitor
    virtual HRESULT SetMonitor(uint32_t monitorId) = 0;

    // Update configuration
    virtual HRESULT UpdateConfig(const CaptureConfig& config) = 0;

    // Get current configuration
    virtual CaptureConfig GetConfig() const noexcept = 0;
};

// Factory function to create capture engine
std::unique_ptr<IScreenCapture> CreateScreenCapture();

// Helper functions
HRESULT EnumerateMonitors(std::vector<Core::MonitorInfo>& monitors);
Core::MonitorInfo GetPrimaryMonitor();
std::optional<Core::MonitorInfo> GetMonitorById(uint32_t id);

// Create Direct3D device for capture
HRESULT CreateD3DDevice(ComPtr<ID3D11Device>& device, ComPtr<ID3D11DeviceContext>& context, D3D_FEATURE_LEVEL* featureLevel = nullptr);

// Create Direct3D device from DXGI adapter
HRESULT CreateD3DDeviceFromAdapter(IDXGIAdapter* adapter, ComPtr<ID3D11Device>& device, ComPtr<ID3D11DeviceContext>& context);

// Downsample frame on GPU
HRESULT DownsampleFrame(
    ID3D11DeviceContext* context,
    ID3D11Texture2D* srcTexture,
    ID3D11Texture2D* dstTexture,
    uint32_t srcWidth, uint32_t srcHeight,
    uint32_t dstWidth, uint32_t dstHeight
);

// Convert texture to CPU-readable format
HRESULT ReadbackTexture(
    ID3D11Device* device,
    ID3D11DeviceContext* context,
    ID3D11Texture2D* srcTexture,
    std::vector<uint8_t>& outData,
    uint32_t& outWidth,
    uint32_t& outHeight,
    uint32_t& outStride
);

} // namespace NitroLight::Capture