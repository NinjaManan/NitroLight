#include <gtest/gtest.h>
#include <NitroLight.Core.hpp>
#include <NitroLight.Color.hpp>

using namespace NitroLight::Core;
using namespace NitroLight::Color;

TEST(ColorExtractorTests, WeightedAverage_Basic) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.downscaleWidth = 32;
    config.downscaleHeight = 18;

    auto extractor = CreateColorExtractor();
    ASSERT_NE(extractor, nullptr);
    ASSERT_EQ(extractor->Initialize(config), S_OK);

    // Create a test frame with a solid color
    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);
    for (size_t i = 0; i < frame.data.size(); i += 4) {
        frame.data[i + 0] = 100;  // B
        frame.data[i + 1] = 150;  // G
        frame.data[i + 2] = 200;  // R
        frame.data[i + 3] = 255;  // A
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ExtractedColors result = extractor->ExtractColors(frame);

    EXPECT_GT(result.confidence, 0.5f);
    EXPECT_NEAR(result.dominantColor.r, 200, 10);
    EXPECT_NEAR(result.dominantColor.g, 150, 10);
    EXPECT_NEAR(result.dominantColor.b, 100, 10);
}

TEST(ColorExtractorTests, DominantColor_RedRegion) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::DominantColor;
    config.downscaleWidth = 32;
    config.downscaleHeight = 18;

    auto extractor = CreateColorExtractor();
    ASSERT_NE(extractor, nullptr);
    ASSERT_EQ(extractor->Initialize(config), S_OK);

    // Create frame with red region in center
    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);

    // Fill center region with red
    for (uint32_t y = 12; y < 24; ++y) {
        uint8_t* row = frame.GetScanline(y);
        for (uint32_t x = 16; x < 48; ++x) {
            row[x * 4 + 0] = 0;     // B
            row[x * 4 + 1] = 0;     // G
            row[x * 4 + 2] = 255;   // R
            row[x * 4 + 3] = 255;   // A
        }
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ExtractedColors result = extractor->ExtractColors(frame);

    EXPECT_GT(result.confidence, 0.3f);
    EXPECT_GT(result.dominantColor.r, result.dominantColor.g);
    EXPECT_GT(result.dominantColor.r, result.dominantColor.b);
}

TEST(ColorExtractorTests, HSVAnalysis_Colorful) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::HSVAnalysis;
    config.downscaleWidth = 32;
    config.downscaleHeight = 18;

    auto extractor = CreateColorExtractor();
    ASSERT_NE(extractor, nullptr);
    ASSERT_EQ(extractor->Initialize(config), S_OK);

    // Create frame with multiple colors
    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);

    // Top half - blue
    for (uint32_t y = 0; y < 18; ++y) {
        uint8_t* row = frame.GetScanline(y);
        for (uint32_t x = 0; x < 64; ++x) {
            row[x * 4 + 0] = 255;  // B
            row[x * 4 + 1] = 0;    // G
            row[x * 4 + 2] = 0;    // R
            row[x * 4 + 3] = 255;
        }
    }
    // Bottom half - yellow
    for (uint32_t y = 18; y < 36; ++y) {
        uint8_t* row = frame.GetScanline(y);
        for (uint32_t x = 0; x < 64; ++x) {
            row[x * 4 + 0] = 0;    // B
            row[x * 4 + 1] = 255;  // G
            row[x * 4 + 2] = 255;  // R
            row[x * 4 + 3] = 255;
        }
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ExtractedColors result = extractor->ExtractColors(frame);

    EXPECT_GT(result.confidence, 0.0f);
    // Should detect one of the dominant colors
}

TEST(ColorExtractorTests, SaturationWeighted_IgnoresGray) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::SaturationWeighted;
    config.downscaleWidth = 32;
    config.downscaleHeight = 18;

    auto extractor = CreateColorExtractor();
    ASSERT_NE(extractor, nullptr);
    ASSERT_EQ(extractor->Initialize(config), S_OK);

    // Frame mostly gray with small red region
    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);

    // Fill with gray
    for (size_t i = 0; i < frame.data.size(); i += 4) {
        frame.data[i + 0] = 128;  // B
        frame.data[i + 1] = 128;  // G
        frame.data[i + 2] = 128;  // R
        frame.data[i + 3] = 255;  // A
    }

    // Small red region
    for (uint32_t y = 16; y < 20; ++y) {
        uint8_t* row = frame.GetScanline(y);
        for (uint32_t x = 28; x < 36; ++x) {
            row[x * 4 + 0] = 0;     // B
            row[x * 4 + 1] = 0;     // G
            row[x * 4 + 2] = 255;   // R
            row[x * 4 + 3] = 255;   // A
        }
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ExtractedColors result = extractor->ExtractColors(frame);

    // Saturation weighted should pick up the red
    EXPECT_GT(result.dominantColor.r, result.dominantColor.g);
    EXPECT_GT(result.dominantColor.r, result.dominantColor.b);
}

TEST(ColorExtractorTests, SpatialColors) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.useSpatialWeighting = true;

    auto extractor = CreateColorExtractor();
    ASSERT_NE(extractor, nullptr);
    ASSERT_EQ(extractor->Initialize(config), S_OK);

    // Create frame with left=blue, right=red
    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);

    for (uint32_t y = 0; y < 36; ++y) {
        uint8_t* row = frame.GetScanline(y);
        for (uint32_t x = 0; x < 32; ++x) {
            row[x * 4 + 0] = 255;  // B - left side blue
            row[x * 4 + 1] = 0;
            row[x * 4 + 2] = 0;
            row[x * 4 + 3] = 255;
        }
        for (uint32_t x = 32; x < 64; ++x) {
            row[x * 4 + 0] = 0;    // B
            row[x * 4 + 1] = 0;
            row[x * 4 + 2] = 255;  // R - right side red
            row[x * 4 + 3] = 255;
        }
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    SpatialColorGrid grid = extractor->ExtractSpatialColors(frame, 4, 2);

    // Left zones should be blue-ish, right zones red-ish
    ColorRGB leftColor = grid.At(0, 0);
    ColorRGB rightColor = grid.At(3, 0);

    EXPECT_GT(leftColor.b, leftColor.r);
    EXPECT_GT(rightColor.r, rightColor.b);
}

TEST(ColorProcessingEngineTests, Initialize) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::DominantColor;

    ColorProcessingEngine engine;
    HRESULT hr = engine.Initialize(config);
    EXPECT_EQ(hr, S_OK);
}

TEST(ColorProcessingEngineTests, ProcessFrame) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.smoothingFactor = 0.0f; // No smoothing for test

    ColorProcessingEngine engine;
    ASSERT_EQ(engine.Initialize(config), S_OK);

    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);
    for (size_t i = 0; i < frame.data.size(); i += 4) {
        frame.data[i + 0] = 50;
        frame.data[i + 1] = 100;
        frame.data[i + 2] = 200;
        frame.data[i + 3] = 255;
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ColorRGB result = engine.ProcessFrame(frame);

    EXPECT_GT(result.r, 150);
    EXPECT_GT(result.g, 50);
    EXPECT_GT(result.b, 0);
}

TEST(ColorProcessingEngineTests, TemporalSmoothing) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.smoothingFactor = 0.9f; // High smoothing
    config.transitionSpeed = 0.5f;

    ColorProcessingEngine engine;
    ASSERT_EQ(engine.Initialize(config), S_OK);

    // First frame - red
    CaptureFrame frame1(64, 36);
    std::fill(frame1.data.begin(), frame1.data.end(), 0);
    for (size_t i = 0; i < frame1.data.size(); i += 4) {
        frame1.data[i + 2] = 255; // R
        frame1.data[i + 3] = 255;
    }
    frame1.timestamp = 1;
    frame1.frameNumber = 1;

    ColorRGB result1 = engine.ProcessFrame(frame1);
    EXPECT_EQ(result1.r, 255);
    EXPECT_EQ(result1.g, 0);
    EXPECT_EQ(result1.b, 0);

    // Second frame - blue (sudden change)
    CaptureFrame frame2(64, 36);
    std::fill(frame2.data.begin(), frame2.data.end(), 0);
    for (size_t i = 0; i < frame2.data.size(); i += 4) {
        frame2.data[i + 0] = 255; // B
        frame2.data[i + 3] = 255;
    }
    frame2.timestamp = 2;
    frame2.frameNumber = 2;

    ColorRGB result2 = engine.ProcessFrame(frame2);

    // With high smoothing, should not instantly switch to blue
    // But scene change detection should allow faster transition
    EXPECT_GT(result2.b, 0); // Some blue should be present
}

TEST(ColorProcessingEngineTests, SetTargetColor) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.smoothingFactor = 0.5f;

    ColorProcessingEngine engine;
    ASSERT_EQ(engine.Initialize(config), S_OK);

    engine.SetTargetColor(ColorRGB(100, 200, 50));

    ColorRGB target = engine.GetTargetColor();
    EXPECT_EQ(target.r, 100);
    EXPECT_EQ(target.g, 200);
    EXPECT_EQ(target.b, 50);
}

TEST(ColorProcessingEngineTests, ColorAdjustments) {
    ExtractionConfig config;
    config.algorithm = ColorAlgorithm::WeightedAverage;
    config.intensity = 1.5f;
    config.brightness = 0.8f;
    config.saturation = 1.2f;

    ColorProcessingEngine engine;
    ASSERT_EQ(engine.Initialize(config), S_OK);

    CaptureFrame frame(64, 36);
    std::fill(frame.data.begin(), frame.data.end(), 0);
    for (size_t i = 0; i < frame.data.size(); i += 4) {
        frame.data[i + 0] = 100;
        frame.data[i + 1] = 100;
        frame.data[i + 2] = 100;
        frame.data[i + 3] = 255;
    }
    frame.timestamp = 1;
    frame.frameNumber = 1;

    ColorRGB result = engine.ProcessFrame(frame);

    // With intensity > 1, should push away from gray
    // With brightness < 1, should be dimmer
    // With saturation > 1, should be more saturated
    // Result should not be pure gray anymore
    float sat = ComputeSaturation(result);
    EXPECT_GT(sat, 0.0f);
}

TEST(ColorProcessingEngineTests, Reset) {
    ExtractionConfig config;

    ColorProcessingEngine engine;
    ASSERT_EQ(engine.Initialize(config), S_OK);

    engine.SetTargetColor(ColorRGB(255, 0, 0));
    engine.ProcessFrame(CaptureFrame(64, 36));

    engine.Reset();

    ColorRGB current = engine.GetCurrentColor();
    EXPECT_EQ(current.r, 0);
    EXPECT_EQ(current.g, 0);
    EXPECT_EQ(current.b, 0);
}