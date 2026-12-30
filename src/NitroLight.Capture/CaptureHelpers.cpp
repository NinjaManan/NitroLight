#include "ScreenCapture.hpp"
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <vector>
#include <string>
#include <algorithm>
#include <windows.h>

using Microsoft::WRL::ComPtr;

namespace NitroLight::Capture {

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

// Create D3D11 device
HRESULT CreateD3DDevice(ComPtr<ID3D11Device>& device, ComPtr<ID3D11DeviceContext>& context, D3D_FEATURE_LEVEL* featureLevel) {
    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    flags |= D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    D3D_FEATURE_LEVEL obtainedLevel;
    HRESULT hr = D3D11CreateDevice(
        nullptr,                    // Default adapter
        D3D_DRIVER_TYPE_HARDWARE,   // Hardware driver
        nullptr,                    // No software rasterizer
        flags,                      // Flags
        levels,                     // Feature levels
        ARRAYSIZE(levels),          // Number of feature levels
        D3D11_SDK_VERSION,          // SDK version
        &device,                    // Device
        &obtainedLevel,             // Obtained feature level
        &context                    // Context
    );

    if (SUCCEEDED(hr) && featureLevel) {
        *featureLevel = obtainedLevel;
    }

    return hr;
}

// Create D3D11 device from DXGI adapter
HRESULT CreateD3DDeviceFromAdapter(IDXGIAdapter* adapter, ComPtr<ID3D11Device>& device, ComPtr<ID3D11DeviceContext>& context) {
    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    flags |= D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    D3D_FEATURE_LEVEL obtainedLevel;
    HRESULT hr = D3D11CreateDevice(
        adapter,                    // Specific adapter
        D3D_DRIVER_TYPE_UNKNOWN,    // Unknown since we provide adapter
        nullptr,                    // No software rasterizer
        flags,                      // Flags
        levels,                     // Feature levels
        ARRAYSIZE(levels),          // Number of feature levels
        D3D11_SDK_VERSION,          // SDK version
        &device,                    // Device
        &obtainedLevel,             // Obtained feature level
        &context                    // Context
    );

    return hr;
}

// Downsample frame on GPU
HRESULT DownsampleFrame(
    ID3D11DeviceContext* context,
    ID3D11Texture2D* srcTexture,
    ID3D11Texture2D* dstTexture,
    uint32_t srcWidth, uint32_t srcHeight,
    uint32_t dstWidth, uint32_t dstHeight
) {
    if (!context || !srcTexture || !dstTexture) return E_INVALIDARG;

    // Get device from context
    ComPtr<ID3D11Device> device;
    context->GetDevice(&device);

    // Create render target view for destination
    ComPtr<ID3D11RenderTargetView> rtv;
    HRESULT hr = device->CreateRenderTargetView(dstTexture, nullptr, &rtv);
    if (FAILED(hr)) return hr;

    // Create shader resource view for source
    ComPtr<ID3D11ShaderResourceView> srv;
    hr = device->CreateShaderResourceView(srcTexture, nullptr, &srv);
    if (FAILED(hr)) return hr;

    // Save current state
    ComPtr<ID3D11RenderTargetView> oldRtv;
    ComPtr<ID3D11DepthStencilView> oldDsv;
    context->OMGetRenderTargets(1, &oldRtv, &oldDsv);

    D3D11_VIEWPORT oldViewport;
    UINT numViewports = 1;
    context->RSGetViewports(&numViewports, &oldViewport);

    // Set new render target and viewport
    context->OMSetRenderTargets(1, rtv.GetAddressOf(), nullptr);

    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(dstWidth);
    viewport.Height = static_cast<float>(dstHeight);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    context->RSSetViewports(1, &viewport);

    // Clear destination
    float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    context->ClearRenderTargetView(rtv.Get(), clearColor);

    // Simple blit using CopySubresourceRegion for exact scaling
    // For proper filtering, we'd need a full-screen quad with a shader
    // For now, use CopySubresourceRegion (nearest neighbor)
    // TODO: Implement proper bilinear/bicubic downsampling with a shader
    context->CopySubresourceRegion(
        dstTexture, 0, 0, 0, 0,
        srcTexture, 0, nullptr
    );

    // Restore state
    context->OMSetRenderTargets(1, oldRtv.GetAddressOf(), oldDsv.Get());
    context->RSSetViewports(1, &oldViewport);

    return S_OK;
}

// Readback texture to CPU memory
HRESULT ReadbackTexture(
    ID3D11Device* device,
    ID3D11DeviceContext* context,
    ID3D11Texture2D* srcTexture,
    std::vector<uint8_t>& outData,
    uint32_t& outWidth,
    uint32_t& outHeight,
    uint32_t& outStride
) {
    if (!device || !context || !srcTexture) return E_INVALIDARG;

    D3D11_TEXTURE2D_DESC desc;
    srcTexture->GetDesc(&desc);

    // Create staging texture for CPU readback
    D3D11_TEXTURE2D_DESC stagingDesc = desc;
    stagingDesc.Usage = D3D11_USAGE_STAGING;
    stagingDesc.BindFlags = 0;
    stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    stagingDesc.MiscFlags = 0;

    ComPtr<ID3D11Texture2D> stagingTexture;
    HRESULT hr = device->CreateTexture2D(&stagingDesc, nullptr, &stagingTexture);
    if (FAILED(hr)) return hr;

    // Copy to staging texture
    context->CopyResource(stagingTexture.Get(), srcTexture);

    // Map and read
    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = context->Map(stagingTexture.Get(), 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) return hr;

    outWidth = desc.Width;
    outHeight = desc.Height;
    outStride = mapped.RowPitch;

    size_t dataSize = static_cast<size_t>(mapped.RowPitch) * desc.Height;
    outData.resize(dataSize);
    std::memcpy(outData.data(), mapped.pData, dataSize);

    context->Unmap(stagingTexture.Get(), 0);

    return S_OK;
}

// Enumerate monitors via DXGI
HRESULT EnumerateMonitors(std::vector<Core::MonitorInfo>& monitors) {
    ComPtr<IDXGIFactory6> factory;
    HRESULT hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return hr;

    monitors.clear();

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

            if (!outputDesc.AttachedToDesktop) continue;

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

    // Fallback to primary monitor
    if (monitors.empty()) {
        monitors.push_back(GetPrimaryMonitor());
    }

    return S_OK;
}

// Get primary monitor
Core::MonitorInfo GetPrimaryMonitor() {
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

// Get monitor by ID
std::optional<Core::MonitorInfo> GetMonitorById(uint32_t id) {
    std::vector<Core::MonitorInfo> monitors;
    EnumerateMonitors(monitors);

    for (const auto& monitor : monitors) {
        if (monitor.id == id) {
            return monitor;
        }
    }

    return std::nullopt;
}

// Forward declarations for factory functions (defined in respective backend files)
std::unique_ptr<IScreenCapture> CreateGraphicsCaptureEngine();
std::unique_ptr<IScreenCapture> CreateDesktopDuplicationEngine();

// Factory function to create the best available capture engine
std::unique_ptr<IScreenCapture> CreateScreenCapture() {
    // Try Graphics Capture first (modern, supported on Windows 10 1903+)
    // Fall back to Desktop Duplication
    try {
        return CreateGraphicsCaptureEngine();
    } catch (...) {
        return CreateDesktopDuplicationEngine();
    }
}

} // namespace NitroLight::Capture