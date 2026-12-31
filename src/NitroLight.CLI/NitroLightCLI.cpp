#include <iostream>
#include <windows.h>
#include <thread>
#include <chrono>

#include "src/NitroLight.Core/NitroLight.Core.hpp"
#include "src/NitroLight.Capture/ScreenCapture.hpp"
#include "src/NitroLight.Color/ColorExtraction.hpp"
#include "src/NitroLight.Keyboard/KeyboardInterface.hpp"

using namespace NitroLight;

int main() {
    std::cout << "==============================================================\n";
    std::cout << "                    NitroLight - RGB Sync                      \n";
    std::cout << "         Real-time screen-to-keyboard RGB synchronization      \n";
    std::cout << "==============================================================\n\n";

    // 1. Get monitors
    std::cout << "[1/4] Detecting monitors...\n";
    auto monitors = Capture::ScreenCapture::GetMonitors();
    if (monitors.empty()) {
        std::cerr << "No monitors found!\n";
        return 1;
    }
    std::cout << "    Found " << monitors.size() << " monitor(s)\n";
    for (size_t i = 0; i < monitors.size(); ++i) {
        std::cout << "    [" << i << "] " << monitors[i].name 
                  << " - " << monitors[i].width << "x" << monitors[i].height 
                  << " @" << monitors[i].refreshRate << "Hz" 
                  << (monitors[i].isPrimary ? " (Primary)" : "") << "\n";
    }

    // 2. Create capture engine
    std::cout << "\n[2/4] Initializing screen capture...\n";
    auto capture = Capture::ScreenCapture::Create(monitors[0], Capture::BackendType::Auto);
    if (!capture) {
        std::cerr << "Failed to create capture engine!\n";
        return 1;
    }
    std::cout << "    Capture engine ready\n";

    // 3. Set up color extractor
    std::cout << "\n[3/4] Initializing color extraction...\n";
    Color::ColorExtractionConfig config;
    config.downscaleWidth = 64;
    config.downscaleHeight = 36;
    config.enableTemporalSmoothing = true;
    config.smoothingFactor = 0.7;
    config.transitionSpeed = 0.5;
    config.sceneChangeThreshold = 0.3;
    
    Color::ColorExtractor extractor(config);
    std::cout << "    Color extractor ready (temporal smoothing enabled)\n";

    // 4. Initialize keyboard
    std::cout << "\n[4/4] Initializing keyboard...\n";
    auto keyboard = Keyboard::KeyboardManager::Create();
    if (!keyboard) {
        std::cerr << "No keyboard backend available!\n";
        return 1;
    }
    
    auto caps = keyboard->GetCapabilities();
    std::cout << "    Keyboard: " << caps.modelName << "\n";
    std::cout << "    Zones: " << caps.zoneCount << ", Keys: " << caps.keyCount << "\n";
    std::cout << "    Per-Key: " << (caps.supportsPerKey ? "Yes" : "No") << "\n";

    // Main loop
    std::cout << "\n==============================================================\n";
    std::cout << "  Running... Press Ctrl+C to stop                                   \n";
    std::cout << "==============================================================\n\n";

    bool running = true;
    SetConsoleCtrlHandler([](DWORD ctrlType) -> BOOL {
        if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_CLOSE_EVENT) {
            std::cout << "\nShutting down...\n";
            exit(0);
        }
        return TRUE;
    }, TRUE);

    while (true) {
        try {
            // Capture frame
            auto frame = capture->CaptureNextFrame();
            if (!frame || frame->pixels.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
                continue;
            }

            // Extract color
            auto result = extractor.ProcessFrame(frame->pixels.data(), frame->width, frame->height);
            
            // Apply to keyboard
            keyboard->SetAllZones(result.dominantColor, 0);

            // Print status
            static int frameCount = 0;
            if (++frameCount % 30 == 0) {
                std::cout << "\rFrame: " << frameCount 
                          << " | Dominant: RGB(" << (int)result.dominantColor.r << "," 
                          << (int)result.dominantColor.g << "," 
                          << (int)result.dominantColor.b << ") "
                          << "Conf: " << (int)(result.confidence * 100) << "%   " << std::flush;
            }

            std::this_thread::leep_for(std::chrono::milliseconds(16));
        } catch (const std::exception& e) {
            std::cerr << "\nError: " << e.what() << "\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    return 0;
}
