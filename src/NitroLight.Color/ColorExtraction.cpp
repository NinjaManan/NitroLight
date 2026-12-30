#include "ColorExtraction.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <execution>

namespace NitroLight::Color {

using namespace Core;

// ColorExtractor implementation
class ColorExtractor final : public IColorExtractor {
public:
    ColorExtractor() = default;
    ~ColorExtractor() = default;

    HRESULT Initialize(const ExtractionConfig& config) override {
        config_ = config;
        previousResult_.dominantColor = {0, 0, 0};
        previousResult_.confidence = 0.0f;
        return S_OK;
    }

    ExtractedColors ExtractColors(const Core::CaptureFrame& frame) override {
        ExtractedColors result;
        result.timestamp = frame.timestamp;
        result.frameNumber = frame.frameNumber;

        if (!frame.IsValid()) {
            result.confidence = 0.0f;
            return result;
        }

        // Downsample frame for processing
        auto downsampled = DownsampleFrame(frame, config_.downscaleWidth, config_.downscaleHeight);

        // Extract colors based on algorithm
        switch (config_.algorithm) {
            case Core::ColorAlgorithm::WeightedAverage:
                result = ExtractWeightedAverage(downsampled);
                break;
            case Core::ColorAlgorithm::HSVAnalysis:
                result = ExtractHSVAnalysis(downsampled);
                break;
            case Core::ColorAlgorithm::LabAnalysis:
                result = ExtractLabAnalysis(downsampled);
                break;
            case Core::ColorAlgorithm::KMeansClustering:
                result = ExtractKMeans(downsampled);
                break;
            case Core::ColorAlgorithm::DominantColor:
                result = ExtractDominantColor(downsampled);
                break;
            case Core::ColorAlgorithm::SaturationWeighted:
                result = ExtractSaturationWeighted(downsampled);
                break;
        }

        // Detect scene change
        result.sceneChangeScore = DetectSceneChange(result, previousResult_);

        // Apply post-processing
        result.dominantColor = ApplyColorAdjustments(result.dominantColor);
        result.averageColor = ApplyColorAdjustments(result.averageColor);
        result.weightedColor = ApplyColorAdjustments(result.weightedColor);

        // Update previous result
        previousResult_ = result;

        return result;
    }

    SpatialColorGrid ExtractSpatialColors(const Core::CaptureFrame& frame, uint32_t gridW, uint32_t gridH) override {
        SpatialColorGrid grid(gridW, gridH);

        if (!frame.IsValid()) {
            return grid;
        }

        // Downsample to grid resolution
        auto downsampled = DownsampleFrame(frame, gridW * 16, gridH * 16);

        // Process each grid cell
        uint32_t cellWidth = downsampled.width / gridW;
        uint32_t cellHeight = downsampled.height / gridH;

        for (uint32_t gy = 0; gy < gridH; ++gy) {
            for (uint32_t gx = 0; gx < gridW; ++gx) {
                // Extract region for this cell
                uint32_t x0 = gx * cellWidth;
                uint32_t y0 = gy * cellHeight;
                uint32_t x1 = std::min(x0 + cellWidth, downsampled.width);
                uint32_t y1 = std::min(y0 + cellHeight, downsampled.height);

                // Compute average color for this cell
                ColorRGB sum = {0, 0, 0};
                uint32_t count = 0;
                float weightSum = 0.0f;

                for (uint32_t y = y0; y < y1; ++y) {
                    const uint8_t* row = downsampled.GetScanline(y);
                    for (uint32_t x = x0; x < x1; ++x) {
                        uint8_t b = row[x * 4 + 0];
                        uint8_t g = row[x * 4 + 1];
                        uint8_t r = row[x * 4 + 2];
                        uint8_t a = row[x * 4 + 3];

                        if (a < 128) continue; // Skip transparent

                        float lum = ComputeLuminance({r, g, b});
                        if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                        // Spatial weighting (center-weighted)
                        float weight = 1.0f;
                        if (config_.useSpatialWeighting) {
                            float cx = (x + 0.5f) / downsampled.width;
                            float cy = (y + 0.5f) / downsampled.height;
                            float dx = cx - 0.5f;
                            float dy = cy - 0.5f;
                            weight = std::exp(-(dx*dx + dy*dy) / (2.0f * config_.spatialSigma * config_.spatialSigma));
                        }

                        sum.r += static_cast<uint32_t>(r * weight);
                        sum.g += static_cast<uint32_t>(g * weight);
                        sum.b += static_cast<uint32_t>(b * weight);
                        weightSum += weight;
                        count++;
                    }
                }

                if (count > 0 && weightSum > 0) {
                    grid.At(gx, gy) = ColorRGB{
                        static_cast<uint8_t>(sum.r / weightSum),
                        static_cast<uint8_t>(sum.g / weightSum),
                        static_cast<uint8_t>(sum.b / weightSum)
                    };
                    grid.Weight(gx, gy) = weightSum / static_cast<float>(count);
                }
            }
        }

        return grid;
    }

    HRESULT UpdateConfig(const ExtractionConfig& config) override {
        config_ = config;
        return S_OK;
    }

    ExtractionConfig GetConfig() const noexcept override {
        return config_;
    }

    void Reset() override {
        previousResult_ = ExtractedColors{};
    }

private:
    ExtractionConfig config_;
    ExtractedColors previousResult_;

    // Simple frame structure for processing
    struct ProcessFrame {
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t stride = 0;
        std::vector<uint8_t> data;

        const uint8_t* GetScanline(uint32_t y) const { return data.data() + y * stride; }
    };

    // Downsample frame for processing
    ProcessFrame DownsampleFrame(const Core::CaptureFrame& frame, uint32_t targetW, uint32_t targetH) {
        ProcessFrame result;
        result.width = targetW;
        result.height = targetH;
        result.stride = targetW * 4;
        result.data.resize(targetW * targetH * 4);

        if (!frame.IsValid()) return result;

        float xRatio = static_cast<float>(frame.width) / targetW;
        float yRatio = static_cast<float>(frame.height) / targetH;

        for (uint32_t y = 0; y < targetH; ++y) {
            uint32_t srcY = static_cast<uint32_t>(y * yRatio);
            if (srcY >= frame.height) srcY = frame.height - 1;

            const uint8_t* srcRow = frame.GetScanline(srcY);
            uint8_t* dstRow = result.data.data() + y * result.stride;

            for (uint32_t x = 0; x < targetW; ++x) {
                uint32_t srcX = static_cast<uint32_t>(x * xRatio);
                if (srcX >= frame.width) srcX = frame.width - 1;

                size_t srcIdx = srcX * 4;
                size_t dstIdx = x * 4;

                dstRow[dstIdx + 0] = srcRow[srcIdx + 0]; // B
                dstRow[dstIdx + 1] = srcRow[srcIdx + 1]; // G
                dstRow[dstIdx + 2] = srcRow[srcIdx + 2]; // R
                dstRow[dstIdx + 3] = srcRow[srcIdx + 3]; // A
            }
        }

        return result;
    }

    // Algorithm: Weighted Average
    ExtractedColors ExtractWeightedAverage(const ProcessFrame& frame) {
        ExtractedColors result;

        uint64_t rSum = 0, gSum = 0, bSum = 0;
        double weightSum = 0.0;

        for (uint32_t y = 0; y < frame.height; ++y) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; ++x) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                float sat = ComputeSaturation({r, g, b});
                float weight = 1.0f + sat * config_.saturationWeight + lum * config_.luminanceWeight;

                // Spatial weighting
                if (config_.useSpatialWeighting) {
                    float cx = (x + 0.5f) / frame.width;
                    float cy = (y + 0.5f) / frame.height;
                    float dx = cx - 0.5f;
                    float dy = cy - 0.5f;
                    weight *= std::exp(-(dx*dx + dy*dy) / (2.0f * config_.spatialSigma * config_.spatialSigma));
                }

                rSum += static_cast<uint64_t>(r * weight);
                gSum += static_cast<uint64_t>(g * weight);
                bSum += static_cast<uint64_t>(b * weight);
                weightSum += weight;
            }
        }

        if (weightSum > 0) {
            result.weightedColor = ColorRGB{
                static_cast<uint8_t>(rSum / weightSum),
                static_cast<uint8_t>(gSum / weightSum),
                static_cast<uint8_t>(bSum / weightSum)
            };
            result.dominantColor = result.weightedColor;
            result.averageColor = result.weightedColor;
            result.confidence = std::min(1.0f, static_cast<float>(weightSum / (frame.width * frame.height)));
        }

        return result;
    }

    // Algorithm: HSV Analysis
    ExtractedColors ExtractHSVAnalysis(const ProcessFrame& frame) {
        ExtractedColors result;

        // Histogram in HSV space
        const int HUE_BINS = 36;
        const int SAT_BINS = 10;
        const int VAL_BINS = 10;
        std::vector<double> histogram(HUE_BINS * SAT_BINS * VAL_BINS, 0.0);

        for (uint32_t y = 0; y < frame.height; ++y) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; ++x) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                ColorHSV hsv = ColorHSV::FromRGB({r, g, b});

                int hBin = static_cast<int>(hsv.h / 10.0f) % HUE_BINS;
                int sBin = static_cast<int>(hsv.s * SAT_BINS);
                int vBin = static_cast<int>(hsv.v * VAL_BINS);

                sBin = std::clamp(sBin, 0, SAT_BINS - 1);
                vBin = std::clamp(vBin, 0, VAL_BINS - 1);

                float weight = 1.0f + hsv.s * config_.saturationWeight;
                if (config_.useSpatialWeighting) {
                    float cx = (x + 0.5f) / frame.width;
                    float cy = (y + 0.5f) / frame.height;
                    float dx = cx - 0.5f;
                    float dy = cy - 0.5f;
                    weight *= std::exp(-(dx*dx + dy*dy) / (2.0f * config_.spatialSigma * config_.spatialSigma));
                }

                histogram[(hBin * SAT_BINS + sBin) * VAL_BINS + vBin] += weight;
            }
        }

        // Find dominant hue
        double maxWeight = 0.0;
        int bestHue = 0, bestSat = 0, bestVal = 0;

        for (int h = 0; h < HUE_BINS; ++h) {
            for (int s = 0; s < SAT_BINS; ++s) {
                for (int v = 0; v < VAL_BINS; ++v) {
                    double weight = histogram[(h * SAT_BINS + s) * VAL_BINS + v];
                    if (weight > maxWeight) {
                        maxWeight = weight;
                        bestHue = h;
                        bestSat = s;
                        bestVal = v;
                    }
                }
            }
        }

        if (maxWeight > 0) {
            ColorHSV dominantHSV(
                (bestHue + 0.5f) * 10.0f,
                (bestSat + 0.5f) / SAT_BINS,
                (bestVal + 0.5f) / VAL_BINS
            );
            result.dominantColor = dominantHSV.ToRGB();

            // Compute weighted average as well
            result = ExtractWeightedAverage(frame);
            result.dominantColor = dominantHSV.ToRGB();
            result.confidence = std::min(1.0f, static_cast<float>(maxWeight / (frame.width * frame.height)));
        }

        return result;
    }

    // Algorithm: CIELAB Analysis
    ExtractedColors ExtractLabAnalysis(const ProcessFrame& frame) {
        ExtractedColors result;

        // Use K-means in Lab space for better perceptual clustering
        const int CLUSTERS = config_.kMeansClusters;
        std::vector<ColorLab> centroids(CLUSTERS);
        std::vector<int> counts(CLUSTERS, 0);
        std::vector<double> weights(CLUSTERS, 0.0);

        // Initialize centroids with random samples
        std::vector<ColorLab> samples;
        samples.reserve(frame.width * frame.height / 4);

        for (uint32_t y = 0; y < frame.height; y += 2) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; x += 2) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                samples.push_back(ColorLab::FromRGB({r, g, b}));
            }
        }

        if (samples.empty()) return result;

        // Initialize centroids
        std::mt19937 rng(12345);
        std::uniform_int_distribution<size_t> dist(0, samples.size() - 1);
        for (int i = 0; i < CLUSTERS; ++i) {
            centroids[i] = samples[dist(rng)];
        }

        // K-means iterations
        for (int iter = 0; iter < config_.kMeansIterations; ++iter) {
            std::fill(counts.begin(), counts.end(), 0);
            std::fill(weights.begin(), weights.end(), 0.0);
            std::vector<ColorLab> newCentroids(CLUSTERS, {0, 0, 0});

            for (const auto& sample : samples) {
                // Find closest centroid
                double minDist = 1e9;
                int bestCluster = 0;

                for (int c = 0; c < CLUSTERS; ++c) {
                    double dist = ColorDistanceLab(sample, centroids[c]);
                    if (dist < minDist) {
                        minDist = dist;
                        bestCluster = c;
                    }
                }

                newCentroids[bestCluster].l += sample.l;
                newCentroids[bestCluster].a += sample.a;
                newCentroids[bestCluster].b += sample.b;
                counts[bestCluster]++;
                weights[bestCluster] += 1.0;
            }

            bool converged = true;
            for (int c = 0; c < CLUSTERS; ++c) {
                if (counts[c] > 0) {
                    newCentroids[c].l /= counts[c];
                    newCentroids[c].a /= counts[c];
                    newCentroids[c].b /= counts[c];
                    if (ColorDistanceLab(newCentroids[c], centroids[c]) > 1.0) {
                        converged = false;
                    }
                    centroids[c] = newCentroids[c];
                }
            }

            if (converged) break;
        }

        // Find largest cluster
        int bestCluster = 0;
        int maxCount = 0;
        for (int c = 0; c < CLUSTERS; ++c) {
            if (counts[c] > maxCount) {
                maxCount = counts[c];
                bestCluster = c;
            }
        }

        if (maxCount > 0) {
            result.dominantColor = centroids[bestCluster].ToRGB();

            // Also compute weighted average
            result = ExtractWeightedAverage(frame);
            result.dominantColor = centroids[bestCluster].ToRGB();
            result.confidence = std::min(1.0f, static_cast<float>(maxCount) / static_cast<float>(samples.size()));
        }

        return result;
    }

    // Algorithm: K-Means Clustering (RGB space)
    ExtractedColors ExtractKMeans(const ProcessFrame& frame) {
        ExtractedColors result;

        const int CLUSTERS = config_.kMeansClusters;
        std::vector<ColorRGB> centroids(CLUSTERS);
        std::vector<int> counts(CLUSTERS, 0);
        std::vector<double> weights(CLUSTERS, 0.0);

        // Collect samples
        std::vector<ColorRGB> samples;
        samples.reserve(frame.width * frame.height / 4);

        for (uint32_t y = 0; y < frame.height; y += 2) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; x += 2) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                samples.push_back({r, g, b});
            }
        }

        if (samples.empty()) return result;

        // Initialize centroids
        std::mt19937 rng(12345);
        std::uniform_int_distribution<size_t> dist(0, samples.size() - 1);
        for (int i = 0; i < CLUSTERS; ++i) {
            centroids[i] = samples[dist(rng)];
        }

        // K-means iterations
        for (int iter = 0; iter < config_.kMeansIterations; ++iter) {
            std::fill(counts.begin(), counts.end(), 0);
            std::fill(weights.begin(), weights.end(), 0.0);
            std::vector<ColorRGB> newCentroids(CLUSTERS, {0, 0, 0});
            std::vector<uint32_t> rSum(CLUSTERS, 0), gSum(CLUSTERS, 0), bSum(CLUSTERS, 0);

            for (const auto& sample : samples) {
                double minDist = 1e9;
                int bestCluster = 0;

                for (int c = 0; c < CLUSTERS; ++c) {
                    double dr = sample.r - centroids[c].r;
                    double dg = sample.g - centroids[c].g;
                    double db = sample.b - centroids[c].b;
                    double dist = dr*dr + dg*dg + db*db;
                    if (dist < minDist) {
                        minDist = dist;
                        bestCluster = c;
                    }
                }

                rSum[bestCluster] += sample.r;
                gSum[bestCluster] += sample.g;
                bSum[bestCluster] += sample.b;
                counts[bestCluster]++;
                weights[bestCluster] += 1.0;
            }

            bool converged = true;
            for (int c = 0; c < CLUSTERS; ++c) {
                if (counts[c] > 0) {
                    ColorRGB newCent = {
                        static_cast<uint8_t>(rSum[c] / counts[c]),
                        static_cast<uint8_t>(gSum[c] / counts[c]),
                        static_cast<uint8_t>(bSum[c] / counts[c])
                    };
                    double dist = std::sqrt(
                        std::pow(newCent.r - centroids[c].r, 2) +
                        std::pow(newCent.g - centroids[c].g, 2) +
                        std::pow(newCent.b - centroids[c].b, 2)
                    );
                    if (dist > 2.0) converged = false;
                    centroids[c] = newCent;
                }
            }

            if (converged) break;
        }

        // Find largest cluster
        int bestCluster = 0;
        int maxCount = 0;
        for (int c = 0; c < CLUSTERS; ++c) {
            if (counts[c] > maxCount) {
                maxCount = counts[c];
                bestCluster = c;
            }
        }

        if (maxCount > 0) {
            result.dominantColor = centroids[bestCluster];
            result.averageColor = ExtractWeightedAverage(frame).weightedColor;
            result.weightedColor = result.dominantColor;
            result.confidence = std::min(1.0f, static_cast<float>(maxCount) / static_cast<float>(samples.size()));
        }

        return result;
    }

    // Algorithm: Dominant Color (histogram-based)
    ExtractedColors ExtractDominantColor(const ProcessFrame& frame) {
        ExtractedColors result;

        // 3D histogram in RGB space (quantized)
        const int BINS = 8; // 8x8x8 = 512 bins
        std::vector<uint32_t> histogram(BINS * BINS * BINS, 0);

        for (uint32_t y = 0; y < frame.height; ++y) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; ++x) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                int rBin = (r * BINS) / 256;
                int gBin = (g * BINS) / 256;
                int bBin = (b * BINS) / 256;

                rBin = std::clamp(rBin, 0, BINS - 1);
                gBin = std::clamp(gBin, 0, BINS - 1);
                bBin = std::clamp(bBin, 0, BINS - 1);

                float weight = 1.0f;
                if (config_.useSpatialWeighting) {
                    float cx = (x + 0.5f) / frame.width;
                    float cy = (y + 0.5f) / frame.height;
                    float dx = cx - 0.5f;
                    float dy = cy - 0.5f;
                    weight = std::exp(-(dx*dx + dy*dy) / (2.0f * config_.spatialSigma * config_.spatialSigma));
                }

                histogram[(rBin * BINS + gBin) * BINS + bBin] += static_cast<uint32_t>(weight * 100);
            }
        }

        // Find dominant bin
        uint32_t maxCount = 0;
        int bestR = 0, bestG = 0, bestB = 0;

        for (int r = 0; r < BINS; ++r) {
            for (int g = 0; g < BINS; ++g) {
                for (int b = 0; b < BINS; ++b) {
                    uint32_t count = histogram[(r * BINS + g) * BINS + b];
                    if (count > maxCount) {
                        maxCount = count;
                        bestR = r;
                        bestG = g;
                        bestB = b;
                    }
                }
            }
        }

        if (maxCount > 0) {
            result.dominantColor = ColorRGB{
                static_cast<uint8_t>((bestR + 0.5f) * 256.0f / BINS),
                static_cast<uint8_t>((bestG + 0.5f) * 256.0f / BINS),
                static_cast<uint8_t>((bestB + 0.5f) * 256.0f / BINS)
            };

            result = ExtractWeightedAverage(frame);
            result.dominantColor = result.dominantColor;
            result.confidence = std::min(1.0f, static_cast<float>(maxCount) / (frame.width * frame.height * 100.0f));
        }

        return result;
    }

    // Algorithm: Saturation Weighted
    ExtractedColors ExtractSaturationWeighted(const ProcessFrame& frame) {
        ExtractedColors result;

        uint64_t rSum = 0, gSum = 0, bSum = 0;
        double weightSum = 0.0;

        for (uint32_t y = 0; y < frame.height; ++y) {
            const uint8_t* row = frame.GetScanline(y);
            for (uint32_t x = 0; x < frame.width; ++x) {
                uint8_t b = row[x * 4 + 0];
                uint8_t g = row[x * 4 + 1];
                uint8_t r = row[x * 4 + 2];
                uint8_t a = row[x * 4 + 3];

                if (a < 128) continue;

                float lum = ComputeLuminance({r, g, b});
                if (lum < config_.darkThreshold || lum > config_.highlightThreshold) continue;

                float sat = ComputeSaturation({r, g, b});

                // Weight heavily by saturation
                float weight = std::pow(sat, 2.0f) * config_.saturationWeight;

                if (config_.useSpatialWeighting) {
                    float cx = (x + 0.5f) / frame.width;
                    float cy = (y + 0.5f) / frame.height;
                    float dx = cx - 0.5f;
                    float dy = cy - 0.5f;
                    weight *= std::exp(-(dx*dx + dy*dy) / (2.0f * config_.spatialSigma * config_.spatialSigma));
                }

                rSum += static_cast<uint64_t>(r * weight);
                gSum += static_cast<uint64_t>(g * weight);
                bSum += static_cast<uint64_t>(b * weight);
                weightSum += weight;
            }
        }

        if (weightSum > 0) {
            result.dominantColor = ColorRGB{
                static_cast<uint8_t>(rSum / weightSum),
                static_cast<uint8_t>(gSum / weightSum),
                static_cast<uint8_t>(bSum / weightSum)
            };
            result.weightedColor = result.dominantColor;
            result.averageColor = ExtractWeightedAverage(frame).weightedColor;
            result.confidence = std::min(1.0f, static_cast<float>(weightSum / (frame.width * frame.height)));
        }

        return result;
    }

    // Scene change detection
    float DetectSceneChange(const ExtractedColors& current, const ExtractedColors& previous) {
        if (previous.confidence == 0.0f) return 1.0f;

        // Color distance in Lab space
        ColorLab labCurrent = ColorLab::FromRGB(current.dominantColor);
        ColorLab labPrevious = ColorLab::FromRGB(previous.dominantColor);
        float colorDist = ColorDistanceLab(labCurrent, labPrevious) / 100.0f; // Normalize

        // Confidence change
        float confDiff = std::abs(current.confidence - previous.confidence);

        // Combined score
        float score = colorDist * 0.7f + confDiff * 0.3f;
        return std::clamp(score, 0.0f, 1.0f);
    }

    // Color post-processing
    Core::ColorRGB ApplyColorAdjustments(const Core::ColorRGB& color) const {
        Core::ColorRGB result = color;

        // Apply intensity
        if (config_.intensity != 1.0f) {
            result = ApplyIntensity(result, config_.intensity);
        }

        // Apply brightness
        if (config_.brightness != 1.0f) {
            result = ApplyBrightness(result, config_.brightness);
        }

        // Apply saturation
        if (config_.saturation != 1.0f) {
            result = ApplySaturation(result, config_.saturation);
        }

        return result;
    }

    Core::ColorRGB ApplyIntensity(const Core::ColorRGB& color, float intensity) const {
        float r = color.r / 255.0f;
        float g = color.g / 255.0f;
        float b = color.b / 255.0f;

        // Intensity scales the color away from gray
        float gray = (r + g + b) / 3.0f;
        r = gray + (r - gray) * intensity;
        g = gray + (g - gray) * intensity;
        b = gray + (b - gray) * intensity;

        return ColorRGB{
            static_cast<uint8_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f),
            static_cast<uint8_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f),
            static_cast<uint8_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f)
        };
    }

    Core::ColorRGB ApplyBrightness(const Core::ColorRGB& color, float brightness) const {
        return ColorRGB{
            static_cast<uint8_t>(std::clamp(color.r * brightness, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(color.g * brightness, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(color.b * brightness, 0.0f, 255.0f))
        };
    }

    Core::ColorRGB ApplySaturation(const Core::ColorRGB& color, float saturation) const {
        ColorHSV hsv = ColorHSV::FromRGB(color);
        hsv.s = std::clamp(hsv.s * saturation, 0.0f, 1.0f);
        return hsv.ToRGB();
    }
};

// Factory
std::unique_ptr<IColorExtractor> CreateColorExtractor() {
    return std::make_unique<ColorExtractor>();
}

// ColorProcessingEngine implementation
ColorProcessingEngine::ColorProcessingEngine() = default;

ColorProcessingEngine::~ColorProcessingEngine() {
    Shutdown();
}

HRESULT ColorProcessingEngine::Initialize(const ExtractionConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);

    config_ = config;
    extractor_ = CreateColorExtractor();
    HRESULT hr = extractor_->Initialize(config);
    if (FAILED(hr)) return hr;

    // Initialize temporal state
    temporalState_.smoothingFactor = config.smoothingFactor;
    temporalState_.transitionSpeed = config.transitionSpeed;
    temporalState_.sceneChangeThreshold = config.sceneChangeThreshold;
    temporalState_.currentColor = {0, 0, 0};
    temporalState_.targetColor = {0, 0, 0};
    temporalState_.previousColor = {0, 0, 0};
    temporalState_.isTransitioning = false;
    temporalState_.transitionProgress = 0.0f;
    temporalState_.lastUpdateTime = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    temporalState_.framesSinceChange = 0;

    return S_OK;
}

void ColorProcessingEngine::Shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    extractor_.reset();
}

Core::ColorRGB ColorProcessingEngine::ProcessFrame(const Core::CaptureFrame& frame) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!extractor_) return {0, 0, 0};

    // Extract colors
    ExtractedColors extracted = extractor_->ExtractColors(frame);

    // Determine target color based on mode
    Core::ColorRGB targetColor = extracted.dominantColor;

    // Apply temporal smoothing
    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    float deltaTime = (now - temporalState_.lastUpdateTime) / 1e9f; // Convert to seconds
    temporalState_.lastUpdateTime = now;

    Core::ColorRGB smoothedColor = ApplyTemporalSmoothing(targetColor, deltaTime);

    temporalState_.currentColor = smoothedColor;
    temporalState_.targetColor = targetColor;

    return smoothedColor;
}

SpatialColorGrid ColorProcessingEngine::ProcessFrameSpatial(const Core::CaptureFrame& frame, uint32_t gridW, uint32_t gridH) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!extractor_) return SpatialColorGrid(gridW, gridH);

    return extractor_->ExtractSpatialColors(frame, gridW, gridH);
}

void ColorProcessingEngine::SetTargetColor(const Core::ColorRGB& color) {
    std::lock_guard<std::mutex> lock(mutex_);
    temporalState_.targetColor = color;
    temporalState_.isTransitioning = true;
    temporalState_.transitionProgress = 0.0f;
}

HRESULT ColorProcessingEngine::UpdateConfig(const ExtractionConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);

    config_ = config;

    if (extractor_) {
        HRESULT hr = extractor_->UpdateConfig(config);
        if (FAILED(hr)) return hr;
    }

    temporalState_.smoothingFactor = config.smoothingFactor;
    temporalState_.transitionSpeed = config.transitionSpeed;
    temporalState_.sceneChangeThreshold = config.sceneChangeThreshold;

    return S_OK;
}

ExtractionConfig ColorProcessingEngine::GetConfig() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_;
}

Core::ColorRGB ColorProcessingEngine::GetCurrentColor() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return temporalState_.currentColor;
}

Core::ColorRGB ColorProcessingEngine::GetTargetColor() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return temporalState_.targetColor;
}

void ColorProcessingEngine::Reset() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (extractor_) {
        extractor_->Reset();
    }

    temporalState_.currentColor = {0, 0, 0};
    temporalState_.targetColor = {0, 0, 0};
    temporalState_.previousColor = {0, 0, 0};
    temporalState_.isTransitioning = false;
    temporalState_.transitionProgress = 0.0f;
    temporalState_.framesSinceChange = 0;
}

bool ColorProcessingEngine::IsTransitioning() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return temporalState_.isTransitioning;
}

Core::ColorRGB ColorProcessingEngine::ApplyTemporalSmoothing(const Core::ColorRGB& newTarget, float deltaTime) {
    // Check for scene change
    float sceneChange = 0.0f;
    if (temporalState_.framesSinceChange > 0) {
        ColorLab labNew = ColorLab::FromRGB(newTarget);
        ColorLab labCurrent = ColorLab::FromRGB(temporalState_.targetColor);
        sceneChange = ColorDistanceLab(labNew, labCurrent) / 100.0f;
    }

    bool isSceneChange = sceneChange > temporalState_.sceneChangeThreshold;

    if (isSceneChange) {
        // Fast transition for scene changes
        temporalState_.isTransitioning = true;
        temporalState_.transitionProgress = 0.0f;
        temporalState_.framesSinceChange = 0;
    } else {
        temporalState_.framesSinceChange++;
    }

    // Compute smoothing factor based on mode
    float effectiveSmoothing = temporalState_.smoothingFactor;
    if (isSceneChange) {
        effectiveSmoothing = std::min(0.3f, temporalState_.smoothingFactor); // Less smoothing for scene changes
    }

    // Apply exponential moving average
    float alpha = 1.0f - effectiveSmoothing;
    alpha *= temporalState_.transitionSpeed * 2.0f; // Scale by transition speed
    alpha = std::clamp(alpha, 0.01f, 0.5f); // Clamp to reasonable range

    // Adjust alpha based on delta time (assuming 60 FPS baseline)
    alpha *= deltaTime * 60.0f;
    alpha = std::clamp(alpha, 0.001f, 0.8f);

    // Interpolate in Lab space for perceptual uniformity
    Core::ColorRGB smoothed = ColorLerpLab(temporalState_.currentColor, newTarget, alpha);

    temporalState_.isTransitioning = (ColorDistanceLab(ColorLab::FromRGB(smoothed), ColorLab::FromRGB(newTarget)) > 2.0f);
    if (temporalState_.isTransitioning) {
        temporalState_.transitionProgress += alpha;
        temporalState_.transitionProgress = std::min(1.0f, temporalState_.transitionProgress);
    } else {
        temporalState_.transitionProgress = 1.0f;
    }

    return smoothed;
}

Core::ColorRGB ColorProcessingEngine::ApplySpatialSmoothing(const SpatialColorGrid& grid, uint32_t zoneIndex) {
    // For now, just return the zone color
    // Could implement spatial interpolation between adjacent zones
    if (zoneIndex < grid.colors.size()) {
        return grid.colors[zoneIndex];
    }
    return {0, 0, 0};
}

float ColorProcessingEngine::DetectSceneChange(const ExtractedColors& current, const ExtractedColors& previous) {
    if (previous.confidence <= 0.0f) return 0.0f;

    ColorLab labCurrent = ColorLab::FromRGB(current.dominantColor);
    ColorLab labPrevious = ColorLab::FromRGB(previous.dominantColor);
    float distance = ColorDistanceLab(labCurrent, labPrevious) / 100.0f;

    return std::min(1.0f, distance);
}

} // namespace NitroLight::Color