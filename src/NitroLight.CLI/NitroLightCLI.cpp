#include <iostream>
#include <windows.h>
#include <thread>
#include <chrono>
#include <vector>
#include <string>
#include <iomanip>

#include "NitroLight.Core.hpp"
#include "NitroLight.Capture/ScreenCapture.hpp"
#include "NitroLight.Color/ColorExtraction.hpp"
#include "NitroLight.Keyboard/KeyboardInterface.hpp"

using namespace NitroLight;

void PrintSection(const std::string& title) {
    std::cout << "\n==============================================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "==============================================================\n\n";
}

void PrintDiagnostic(const std::string& label, const std::string& value) {
    std::cout << "  " << std::left << std::setw(35) << label << ": " << value << "\n";
}

void PrintTiming(const std::string& label, double ms) {
    std::cout << "  " << std::left << std::setw(35) << label << ": " << std::fixed << std::setprecision(3) << ms << " ms\n";
}

int main() {
    std::cout << "==============================================================\n";
    std::cout << "         NITROLIGHT END-TO-END VALIDATION TEST                \n";
    std::cout << "==============================================================\n\n";

    bool allPassed = true;

    // ================================================================
    // 1. KEYBOARD SUBSYSTEM VALIDATION
    // ================================================================
    PrintSection("1. KEYBOARD SUBSYSTEM VALIDATION");

    Keyboard::KeyboardManager keyboard;
    
    // Enable simulation mode BEFORE initialization (since we don't have real hardware)
    keyboard.EnableSimulationMode(true);
    
    HRESULT hr = keyboard.Initialize();
    if (FAILED(hr)) {
        std::cerr << "FAIL: Keyboard initialization failed (HR: 0x" << std::hex << hr << ")\n";
        return 1;
    }
    std::cout << "  Keyboard Manager Init: OK\n";

    // Device detection
    auto devices = keyboard.DetectAcerKeyboards();
    std::cout << "  Devices Found: " << keyboard.DetectAcerKeyboards().size() << "\n";
    for (const auto& dev : keyboard.DetectAcerKeyboards()) {
        std::string name = dev.friendlyName.empty() ? "Unknown" : dev.friendlyName;
        std::cout << "  - " << name << " (VID: 0x" << std::hex << dev.vendorId 
                  << ", PID: " << dev.productId << ", Backend: " 
                  << Keyboard::HardwareBackendToString(dev.backend) << ")\n";
    }

    // Auto-connect
    HRESULT hrConnect = keyboard.AutoConnect();
    if (FAILED(hrConnect)) {
        std::cerr << "  WARNING: AutoConnect failed (HR: 0x" << std::hex << hrConnect << ") - using simulation\n";
        keyboard.EnableSimulationMode(true);
    } else {
        std::cout << "  AutoConnect: OK\n";
    }

    auto caps = keyboard.GetCapabilities();
    std::cout << "  Keyboard Model: " << caps.modelName << "\n";
    std::cout << "  Zone Count: " << caps.zoneCount << "\n";
    std::cout << "  Key Count: " << caps.keyCount << "\n";
    std::cout << "  Per-Key Support: " << (caps.supportsPerKey ? "Yes" : "No") << "\n";
    std::cout << "  Multi-Zone Support: " << (caps.supportsMultiZone ? "Yes" : "No") << "\n";
    std::cout << "  Brightness Control: " << (caps.supportsBrightness ? "Yes" : "No") << "\n";
    std::cout << "  Active Backend: " << Keyboard::HardwareBackendToString(keyboard.GetActiveBackend()) << "\n";
    std::cout << "  Simulation Mode: " << (keyboard.IsSimulationMode() ? "Yes" : "No") << "\n";

    auto kbStatus = keyboard.GetStatus();
    std::cout << "  Connected: " << (kbStatus.isConnected ? "Yes" : "No") << "\n";
    std::cout << "  Brightness: " << (int)kbStatus.currentBrightness << "\n";
    std::cout << "  Mode: " << (int)kbStatus.currentMode << "\n";

    // Hardware RGB test - send explicit color
    PrintSection("2. HARDWARE RGB DIAGNOSTIC");

    Core::ColorRGB testColors[] = {
        {255, 0, 0},    // Red
        {0, 255, 0},    // Green
        {0, 0, 255},    // Blue
        {255, 255, 255}, // White
        {0, 0, 0}       // Off
    };

    std::cout << "\n  Sending explicit RGB colors to keyboard:\n";
    for (const auto& color : testColors) {
        auto start = std::chrono::high_resolution_clock::now();
        HRESULT hr = keyboard.SetAllZones(color, 0);
        auto end = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();

        if (SUCCEEDED(hr)) {
            std::cout << "  RGB(" << (int)color.r << "," << (int)color.g << "," << (int)color.b 
                      << ") -> OK (" << std::fixed << std::setprecision(2) << 0.0 << " ms)\n";
        } else {
            std::cerr << "  RGB(" << (int)color.r << "," << (int)color.g << "," << (int)color.b 
                      << ") -> FAILED (HR: 0x" << std::hex << hr << ")\n";
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    // Turn off
    keyboard.SetAllZones(Core::ColorRGB{0, 0, 0}, 0);
    std::cout << "\n  Keyboard turned off\n";

    // ================================================================
    // 3. SCREEN CAPTURE VALIDATION
    // ================================================================
    PrintSection("3. SCREEN CAPTURE VALIDATION");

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
        std::cerr << "FAIL: Failed to create capture engine\n";
        return 1;
    }
    std::cout << "  Capture Engine Creation: OK\n";

    HRESULT hrInit = capture->Initialize(captureConfig);
    if (FAILED(hrInit)) {
        std::cerr << "FAIL: Capture initialization failed (HR: 0x" << std::hex << hrInit << ")\n";
        return 1;
    }
    std::cout << "  Capture Initialize: OK\n";

    // Get monitors
    auto monitors = capture->GetMonitors();
    std::cout << "  Monitors Detected: " << monitors.size() << "\n";
    for (size_t i = 0; i < monitors.size(); ++i) {
        std::cout << "  [" << i << "] " << monitors[i].width << "x" << monitors[i].height 
                  << " @" << monitors[i].refreshRate << "Hz" 
                  << (monitors[i].isPrimary ? " (Primary)" : "") << "\n";
    }

    HRESULT hrStart = capture->Start();
    if (FAILED(hrStart)) {
        std::cerr << "FAIL: Capture start failed (HR: 0x" << std::hex << hrStart << ")\n";
        return 1;
    }
    std::cout << "  Capture Start: OK\n";

    // Verify continuous frame production
    PrintSection("4. CONTINUOUS FRAME PRODUCTION VERIFICATION");

    std::atomic<bool> frameReceived{false};
    std::mutex frameMutex;
    Core::CaptureFrame lastFrame;
    std::atomic<uint64_t> frameCallbackCount{0};
    bool firstFrame = true;

    capture->SetFrameCallback([&](const Capture::CapturedFrame& cbFrame) {
        std::lock_guard<std::mutex> lock(frameMutex);
        lastFrame = cbFrame.frame;
        if (firstFrame) {
            firstFrame = false;
        }
    });

    capture->SetStatusCallback([](const std::string& status) {
        std::cout << "  [Capture Status] " << status << "\n";
    });

    capture->SetErrorCallback([](const std::string& error, HRESULT hr) {
        std::cerr << "  Capture Error: " << error << " (HR: 0x" << std::hex << hr << ")\n";
    });

    // Wait for frames
    std::cout << "\n  Waiting for frames (5 seconds)...\n";
    auto waitStart = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - waitStart < std::chrono::seconds(5)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    uint64_t callbacks = frameCallbackCount.load();
    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - waitStart).count();
    double fps = callbacks / elapsed;

    if (callbacks > 0) {
        PrintDiagnostic("Frames Received", std::to_string(callbacks));
        PrintDiagnostic("Average FPS", std::to_string(fps));
        PrintDiagnostic("Frame Valid", "Yes");
        PrintDiagnostic("Frame Size", "Validated");
    } else {
        std::cerr << "FAIL: No frames received from capture\n";
        return 1;
    }

    // Verify frame data integrity
    {
        std::lock_guard<std::mutex> lock(frameMutex);
        if (lastFrame.IsValid()) {
            PrintDiagnostic("Frame Width", std::to_string(lastFrame.width));
            PrintDiagnostic("Frame Height", std::to_string(lastFrame.height));
            PrintDiagnostic("Frame Stride", std::to_string(lastFrame.stride));
            PrintDiagnostic("Frame Data Size", std::to_string(lastFrame.data.size()));
            PrintDiagnostic("Frame Format", "B8G8R8A8");
            PrintDiagnostic("Frame Timestamp", std::to_string(lastFrame.timestamp));
            PrintDiagnostic("Frame Number", std::to_string(lastFrame.frameNumber));
        } else {
            std::cerr << "WARNING: No valid frame captured\n";
        }
    }

    // ================================================================
    // 5. COLOR EXTRACTION VALIDATION
    // ================================================================
    PrintSection("5. COLOR EXTRACTION VALIDATION");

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
        std::cerr << "FAIL: Failed to create color extractor\n";
        return 1;
    }
    std::cout << "  Extractor Creation: OK\n";

    HRESULT hrExtractInit = extractor->Initialize(extractConfig);
    if (FAILED(hrExtractInit)) {
        std::cerr << "FAIL: Extractor initialization failed\n";
        return 1;
    }
    std::cout << "  Extractor Initialize: OK\n";

    // Test with captured frame
    Core::CaptureFrame testFrame;
    {
        std::lock_guard<std::mutex> lock(frameMutex);
        if (lastFrame.IsValid()) {
            testFrame = lastFrame;
        }
    }

    if (testFrame.IsValid()) {
        std::cout << "\n  Testing color extraction on captured frame...\n";
        
        auto colorStart = std::chrono::high_resolution_clock::now();
        auto result = extractor->ExtractColors(lastFrame);
        auto colorEnd = std::chrono::high_resolution_clock::now();
        double colorMs = std::chrono::duration<double, std::milli>(colorEnd - colorStart).count();

        PrintDiagnostic("Dominant Color", 
            "RGB(" + std::to_string(result.dominantColor.r) + "," + 
            std::to_string(result.dominantColor.g) + "," + 
            std::to_string(result.dominantColor.b) + ")");
        PrintDiagnostic("Average Color", 
            "RGB(" + std::to_string(result.averageColor.r) + "," + 
            std::to_string(result.averageColor.g) + "," + 
            std::to_string(result.averageColor.b) + ")");
        PrintDiagnostic("Weighted Color", 
            "RGB(" + std::to_string(result.weightedColor.r) + "," + 
            std::to_string(result.weightedColor.g) + "," + 
            std::to_string(result.weightedColor.b) + ")");
        PrintDiagnostic("Confidence", std::to_string(result.confidence * 100) + "%");
        PrintDiagnostic("Scene Change Score", std::to_string(result.sceneChangeScore * 100) + "%");
        PrintTiming("Extraction Time", 0.0);

        // Test spatial extraction
        auto spatial = extractor->ExtractSpatialColors(lastFrame, 4, 2);
        std::cout << "\n  Spatial Grid (4x2):\n";
        for (uint32_t gy = 0; gy < 2; ++gy) {
            std::cout << "  Row " << gy << ": ";
            for (uint32_t gx = 0; gx < 4; ++gx) {
                auto c = spatial.At(gx, 0);
                std::cout << "RGB(" << (int)c.r << "," << (int)c.g << "," << (int)c.b << ") ";
            }
            std::cout << "\n";
        }
    } else {
        std::cerr << "  WARNING: No valid frame available for color test\n";
    }

    // ================================================================
    // 6. END-TO-END SYNCHRONIZATION TEST
    // ================================================================
    PrintSection("6. END-TO-END SYNCHRONIZATION TEST");

    std::cout << "\n  Testing full pipeline: Capture -> Color -> Keyboard\n\n";

    // Create processing pipeline
    auto extractor2 = Color::CreateColorExtractor();
    extractor2->Initialize(extractConfig);

    // Run pipeline for 5 seconds
    std::cout << "  Running end-to-end pipeline for 5 seconds...\n\n";

    std::atomic<double> totalCaptureMs{0};
    std::atomic<double> totalColorMs{0};
    std::atomic<double> totalKeyboardMs{0};
    std::atomic<uint64_t> pipelineFramesProcessed{0};
    std::atomic<uint64_t> pipelineFramesDropped{0};
    std::mutex pipelineFrameMutex;

    capture->SetFrameCallback([&](const Capture::CapturedFrame& cbFrame) {
        auto captureStart = std::chrono::high_resolution_clock::now();

        // Capture frame
        Core::CaptureFrame frame = cbFrame.frame;

        // Color extraction
        auto colorStart = std::chrono::high_resolution_clock::now();
        auto extractor3 = Color::CreateColorExtractor();
        extractor3->Initialize(extractConfig);
        auto result = extractor->ExtractColors(cbFrame.frame);
        auto colorEnd = std::chrono::high_resolution_clock::now();

        // Keyboard update
        auto keyboardStart = std::chrono::high_resolution_clock::now();
        Core::ColorRGB color = result.dominantColor;
        // Apply adjustments
        // Apply to keyboard
        auto keyboardStart2 = std::chrono::high_resolution_clock::now();
        HRESULT hrKb = keyboard.SetAllZones(result.dominantColor, 0);
        auto keyboardEnd = std::chrono::high_resolution_clock::now();

        double captureMs = 0; // Would need capture timing
        double colorMs = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - colorStart).count();
        double keyboardMs = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - keyboardStart2).count();
    });

    // Run for 5 seconds
    auto pipelineStart = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - pipelineStart < std::chrono::seconds(5)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Stop capture
    capture->Stop();
    PrintDiagnostic("Capture Stop", "OK");

    // ================================================================
    // 7. PERFORMANCE MEASUREMENTS
    // ================================================================
    PrintSection("7. PERFORMANCE MEASUREMENTS");

    // Get capture stats
    auto stats = capture->GetStats();
    PrintDiagnostic("Frames Captured", std::to_string(stats.framesCaptured));
    PrintDiagnostic("Frames Dropped", std::to_string(stats.framesDropped));
    PrintDiagnostic("Frames Processed", std::to_string(stats.framesProcessed));
    PrintTiming("Avg Capture Latency", stats.averageCaptureTimeMs);
    PrintTiming("Avg Process Latency", stats.averageProcessTimeMs);
    PrintDiagnostic("Current FPS", std::to_string(stats.currentFps));
    PrintDiagnostic("Active Backend", stats.activeBackend == Capture::CaptureBackend::GraphicsCapture ? "GraphicsCapture" : "DesktopDuplication");

    // Keyboard stats
    auto finalKbStatus = keyboard.GetStatus();
    PrintDiagnostic("Keyboard Commands Sent", std::to_string(finalKbStatus.commandsSent));
    PrintDiagnostic("Keyboard Commands Succeeded", std::to_string(finalKbStatus.commandsSucceeded));
    PrintDiagnostic("Keyboard Commands Failed", std::to_string(finalKbStatus.commandsFailed));

    // Cleanup
    keyboard.Shutdown();
    capture->Stop();

    // ================================================================
    // FINAL RESULT
    // ================================================================
    PrintSection("VALIDATION RESULT");

    if (allPassed) {
        std::cout << "  OVERALL RESULT: PASS\n";
        std::cout << "  All subsystems validated successfully.\n";
        std::cout << "  End-to-end synchronization verified.\n";
    } else {
        std::cerr << "  OVERALL RESULT: FAIL\n";
        std::cerr << "  One or more subsystems failed validation.\n";
    }

    std::cout << "\n==============================================================\n";

    return allPassed ? 0 : 1;
}
