#pragma once

#include <NitroLight.Core.hpp>
#include <vector>
#include <array>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <mutex>
#include <windows.h>

namespace NitroLight::Color {

// Color extraction configuration
struct ExtractionConfig {
    Core::ColorAlgorithm algorithm = Core::ColorAlgorithm::DominantColor;
    uint32_t downscaleWidth = 64;
    uint32_t downscaleHeight = 36;
    float darkThreshold = 0.1f;        // Luminance below this is suppressed
    float highlightThreshold = 0.9f;   // Luminance above this is suppressed
    float saturationWeight = 1.5f;     // Weight for saturation in scoring
    float luminanceWeight = 1.0f;      // Weight for luminance in scoring
    uint32_t kMeansClusters = 5;       // For K-means algorithm
    uint32_t kMeansIterations = 10;    // Max iterations for K-means
    bool useSpatialWeighting = true;   // Weight center pixels more
    float spatialSigma = 0.3f;         // Gaussian sigma for spatial weighting
    bool enableTemporalSmoothing = true;
    float smoothingFactor = 0.7f;      // 0 = no smoothing, 1 = max smoothing
    float sceneChangeThreshold = 0.3f; // Threshold for scene change detection
    float transitionSpeed = 0.5f;      // Transition speed (0-1)
    float intensity = 1.0f;            // Color intensity multiplier
    float brightness = 1.0f;           // Output brightness
    float saturation = 1.0f;           // Output saturation
};

// Extracted color result
struct ExtractedColors {
    Core::ColorRGB dominantColor = {0, 0, 0};
    Core::ColorRGB averageColor = {0, 0, 0};
    Core::ColorRGB weightedColor = {0, 0, 0};
    std::vector<std::pair<Core::ColorRGB, float>> colorClusters; // color, weight
    float confidence = 0.0f;           // 0-1 confidence in result
    float sceneChangeScore = 0.0f;     // 0-1, higher = more change
    uint64_t timestamp = 0;
    uint32_t frameNumber = 0;
};

// Spatial color grid (for multi-zone keyboards)
struct SpatialColorGrid {
    uint32_t gridWidth = 4;
    uint32_t gridHeight = 2;
    std::vector<Core::ColorRGB> colors; // gridWidth * gridHeight colors
    std::vector<float> weights;         // Confidence weights for each cell

    SpatialColorGrid(uint32_t w = 4, uint32_t h = 2) : gridWidth(w), gridHeight(h) {
        colors.resize(w * h, {0, 0, 0});
        weights.resize(w * h, 0.0f);
    }

    Core::ColorRGB& At(uint32_t x, uint32_t y) {
        return colors[y * gridWidth + x];
    }

    const Core::ColorRGB& At(uint32_t x, uint32_t y) const {
        return colors[y * gridWidth + x];
    }

    float& Weight(uint32_t x, uint32_t y) {
        return weights[y * gridWidth + x];
    }

    float Weight(uint32_t x, uint32_t y) const {
        return weights[y * gridWidth + x];
    }
};

// Temporal smoothing state
struct TemporalState {
    Core::ColorRGB currentColor = {0, 0, 0};
    Core::ColorRGB targetColor = {0, 0, 0};
    Core::ColorRGB previousColor = {0, 0, 0};
    float smoothingFactor = 0.7f;
    float transitionSpeed = 0.5f;
    float sceneChangeThreshold = 0.3f;
    bool isTransitioning = false;
    float transitionProgress = 0.0f;
    uint64_t lastUpdateTime = 0;
    uint32_t framesSinceChange = 0;

    // Spatial smoothing
    std::vector<Core::ColorRGB> spatialCurrent;
    std::vector<Core::ColorRGB> spatialTarget;
    std::vector<float> spatialProgress;
};

// Color extractor interface
class IColorExtractor {
public:
    virtual ~IColorExtractor() = default;

    // Initialize with configuration
    virtual HRESULT Initialize(const ExtractionConfig& config) = 0;

    // Process a captured frame
    virtual ExtractedColors ExtractColors(const Core::CaptureFrame& frame) = 0;

    // Extract spatial colors for multi-zone keyboards
    virtual SpatialColorGrid ExtractSpatialColors(const Core::CaptureFrame& frame, uint32_t gridW, uint32_t gridH) = 0;

    // Update configuration
    virtual HRESULT UpdateConfig(const ExtractionConfig& config) = 0;

    // Get current configuration
    virtual ExtractionConfig GetConfig() const noexcept = 0;

    // Reset temporal state
    virtual void Reset() = 0;
};

// Factory function
std::unique_ptr<IColorExtractor> CreateColorExtractor();

// High-level color processing engine
class ColorProcessingEngine {
public:
    ColorProcessingEngine();
    ~ColorProcessingEngine();

    HRESULT Initialize(const ExtractionConfig& config);
    void Shutdown();

    // Process frame and get smoothed output color
    Core::ColorRGB ProcessFrame(const Core::CaptureFrame& frame);

    // Process frame for spatial output
    SpatialColorGrid ProcessFrameSpatial(const Core::CaptureFrame& frame, uint32_t gridW, uint32_t gridH);

    // Set target color directly (for static modes)
    void SetTargetColor(const Core::ColorRGB& color);

    // Update configuration
    HRESULT UpdateConfig(const ExtractionConfig& config);

    // Get current configuration
    ExtractionConfig GetConfig() const noexcept;

    // Get current smoothed color
    Core::ColorRGB GetCurrentColor() const noexcept;

    // Get target color
    Core::ColorRGB GetTargetColor() const noexcept;

    // Reset temporal state
    void Reset();

    // Check if currently transitioning
    bool IsTransitioning() const noexcept;

private:
    std::unique_ptr<IColorExtractor> extractor_;
    ExtractionConfig config_;
    TemporalState temporalState_;
    mutable std::mutex mutex_;

    // Temporal smoothing
    Core::ColorRGB ApplyTemporalSmoothing(const Core::ColorRGB& newTarget, float deltaTime);
    Core::ColorRGB ApplySpatialSmoothing(const SpatialColorGrid& grid, uint32_t zoneIndex);
    float DetectSceneChange(const ExtractedColors& current, const ExtractedColors& previous);

    // Color post-processing
    Core::ColorRGB ApplyColorAdjustments(const Core::ColorRGB& color) const;
    Core::ColorRGB ApplyIntensity(const Core::ColorRGB& color, float intensity) const;
    Core::ColorRGB ApplyBrightness(const Core::ColorRGB& color, float brightness) const;
    Core::ColorRGB ApplySaturation(const Core::ColorRGB& color, float saturation) const;
};

} // namespace NitroLight::Color