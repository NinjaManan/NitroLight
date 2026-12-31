#include <iostream>
#include <windows.h>
#include <thread>
#include <chrono>
#include <vector>
#include <string>

#include "NitroLight.Core.hpp"
#include "ScreenCapture.hpp"
#include "ColorExtraction.hpp"
#include "KeyboardInterface.hpp"

using namespace NitroLight;

int main() {
    std::cout << "==============================================================\n";
    std::cout << "                    NitroLight - RGB Sync                      \n";
    std::cout << "         Real-time screen-to-keyboard RGB synchronization      \n";
    std::cout << "==============================================================\n\n";

    // 1. Get monitors
    std::cout << "[1/4] Detecting monitors...\n";
    std::vector<Core::MonitorInfo> monitors;
    HRESULT hr_mon = Capture::EnumerateMonitors(monitors);
    if (FAILED(hr_mon) || monitors.empty()) {
        std::cerr << "No monitors found!\n";
        return 1;
    }
    std::cout << "    Found " << monitors.size() << " monitor(s)\n";
    for (size_t i = 0; i < monitors.size(); ++i) {
        std::cout << "    [" << i << "] " 
                  << " - " << monitors[i].width << "x" << monitors[i].height 
                  << " @" << monitors[i].refreshRate << "Hz" 
                  << (monitors[i].isPrimary ? " (Primary)" : "") << "\n";
    }

    // 2. Create capture engine
    std::cout << "\n[2/4] Initializing screen capture...\n";
    Capture::CaptureConfig captureConfig;
    captureConfig.backend = Capture::CaptureBackend::Auto;
    captureConfig.targetFps = 60;
    captureConfig.maxWidth = 1920;
    captureConfig.maxHeight = 1080;
    captureConfig.allowHDR = true;
    captureConfig.captureCursor = false;
    captureConfig.preferHardwareAcceleration = true;
    captureConfig.monitorId = 0;
    captureConfig.downscaleFactor = 1.0f;

    auto capture = Capture::CreateScreenCapture();
    if (!capture) {
        std::cerr << "Failed to create capture engine!\n";
        return 1;
    }
    
    HRESULT hr_cap_init = capture->Initialize(captureConfig);
    if (FAILED(hr_cap_init)) {
        std::cerr << "Failed to initialize capture engine! HR: " << std::hex << hr_cap_init << "\n";
        return 1;
    }
    
    HRESULT hr_start = capture->Start();
    if (FAILED(hr_start)) {
        std::cerr << "Failed to start capture! HR: " << std::hex << hr_start << "\n";
        return 1;
    }
    std::cout << "    Capture engine ready\n";

    // 3. Set up color extractor
    std::cout << "\n[3/4] Initializing color extraction...\n";
    Color::ExtractionConfig extractConfig;
    extractConfig.algorithm = Core::ColorAlgorithm::DominantColor;
    extractConfig.downscaleWidth = 64;
    extractConfig.downscaleHeight = 36;
    extractConfig.enableTemporalSmoothing = true;
    extractConfig.smoothingFactor = 0.7f;
    extractConfig.transitionSpeed = 0.5f;
    extractConfig.sceneChangeThreshold = 0.3f;
    
    auto extractor = Color::CreateColorExtractor();
    if (!extractor) {
        std::cerr << "Failed to create color extractor!\n";
        return 1;
    }
    
    HRESULT hr_ext_init = extractor->Initialize(extractConfig);
    if (FAILED(hr_ext_init)) {
        std::cerr << "Failed to initialize color extractor! HR: " << std::hex << hr_ext_init << "\n";
        return 1;
    }
    std::cout << "    Color extractor ready (temporal smoothing enabled)\n";

    // 4. Initialize keyboard
    std::cout << "\n[4/4] Initializing keyboard...\n";
    Keyboard::KeyboardManager keyboard;
    HRESULT hr_kb_init = keyboard.Initialize();
    if (FAILED(hr_kb_init)) {
        std::cerr << "Failed to initialize keyboard manager! HR: " << std::hex << hr_kb_init << "\n";
        return 1;
    }
    
    HRESULT hr_connect = keyboard.AutoConnect();
    if (FAILED(hr_connect)) {
        std::cerr << "Failed to auto-connect keyboard! HR: " << std::hex << hr_connect << "\n";
        std::cerr << "Continuing in simulation mode...\n";
    }
    
    auto caps = keyboard.GetCapabilities();
    std::cout << "    Keyboard: " << caps.modelName << "\n";
    std::cout << "    Zones: " << caps.zoneCount << ", Keys: " << caps.keyCount << "\n";
    std::cout << "    Per-Key: " << (caps.supportsPerKey ? "Yes" : "No") << "\n";

    // Main loop
    std::cout << "\n==============================================================\n";
    std::cout << "  Running... Press Ctrl+C to stop                                   \n";
    std::cout << "==============================================================\n\n";

    SetConsoleCtrlHandler([](DWORD ctrlType) -> BOOL {
        if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_CLOSE_EVENT) {
            std::cout << "\nShutting down...\n";
            exit(0);
        }
        return TRUE;
    }, TRUE);

    int frameCount = 0;
    float hue = 0.0f;

    while (true) {
        try {
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            static int frameCount = 0;
            if (++frameCount % 30 == 0) {
                // Test keyboard with a cycling color
                static float hue = 0.0f;
                hue += 15.0f;
                if (hue >= 360.0f) hue = 0.0f;
                
                Core::ColorRGB colorVal;
                // HSV to RGB
                float c = 1.0f;
                float x = c * (1 - std::abs(std::fmod(hue / 60.0f, 2) - 1));
                float m = 0.0f;
                float r, g, b;
                if (hue < 60) { r = 1.0f; g = x; b = 0.0f; }
                else if (hue < 120) { r = x; g = 1.0f; b = 0.0f; }
                else if (hue < 180) { r = 0.0f; g = x; b = 1.0f; }
                else if (hue < 240) { r = 0.0f; g = x; b = 1.0f; }
                else if (hue < 300) { r = x; g = 0.0f; b = 1.0f; }
                else { r = 1.0f; g = 0.0f; b = x; }
                
                Core::ColorRGB colorVal2;
                colorVal2.r = static_cast<uint8_t>((r) * 255);
                colorVal2.g = static_cast<uint8_t>((g) * 255);
                colorVal2.b = static_cast<uint8_t>((b) * 255);
                
                keyboard.SetAllZones(colorVal2, 0);
                
                std::cout << "\rFrame: " << (frameCount++) 
                          << " | Color: RGB(" << (int)colorVal2.r << "," 
                          << (int)colorVal2.g << "," 
                          << (int)colorVal2.b << ")   " << std::flush;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        } catch (const std::exception& e) {
            std::cerr << "\nError: " << e.what() << "\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    return 0;
}
