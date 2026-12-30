#include "NitroLight.Core.hpp"
#include <cmath>
#include <algorithm>

namespace NitroLight::Core {

// ColorHSV implementation
ColorHSV ColorHSV::FromRGB(const ColorRGB& rgb) noexcept {
    float r = rgb.r / 255.0f;
    float g = rgb.g / 255.0f;
    float b = rgb.b / 255.0f;

    float maxVal = std::max({r, g, b});
    float minVal = std::min({r, g, b});
    float delta = maxVal - minVal;

    ColorHSV hsv;
    hsv.v = maxVal;

    if (delta < 1e-6f) {
        hsv.h = 0.0f;
        hsv.s = 0.0f;
        return hsv;
    }

    hsv.s = delta / maxVal;

    if (maxVal == r) {
        hsv.h = 60.0f * std::fmod((g - b) / delta, 6.0f);
    } else if (maxVal == g) {
        hsv.h = 60.0f * ((b - r) / delta + 2.0f);
    } else {
        hsv.h = 60.0f * ((r - g) / delta + 4.0f);
    }

    if (hsv.h < 0.0f) hsv.h += 360.0f;

    return hsv;
}

ColorRGB ColorHSV::ToRGB() const noexcept {
    float h = h;
    float s = s;
    float v = v;

    if (s <= 0.0f) {
        uint8_t val = static_cast<uint8_t>(v * 255.0f);
        return ColorRGB{val, val, val};
    }

    h = std::fmod(h, 360.0f);
    if (h < 0.0f) h += 360.0f;

    float c = v * s;
    float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r, g, b;

    if (h < 60.0f) {
        r = c; g = x; b = 0;
    } else if (h < 120.0f) {
        r = x; g = c; b = 0;
    } else if (h < 180.0f) {
        r = 0; g = c; b = x;
    } else if (h < 240.0f) {
        r = 0; g = x; b = c;
    } else if (h < 300.0f) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }

    return ColorRGB{
        static_cast<uint8_t>((r + m) * 255.0f),
        static_cast<uint8_t>((g + m) * 255.0f),
        static_cast<uint8_t>((b + m) * 255.0f)
    };
}

// ColorLab implementation (simplified sRGB -> Lab conversion)
ColorLab ColorLab::FromRGB(const ColorRGB& rgb) noexcept {
    // sRGB to linear RGB
    auto toLinear = [](float c) -> float {
        c /= 255.0f;
        return (c <= 0.04045f) ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    };

    float r = toLinear(rgb.r);
    float g = toLinear(rgb.g);
    float b = toLinear(rgb.b);

    // Linear RGB to XYZ (D65)
    float x = r * 0.4124564f + g * 0.3575761f + b * 0.1804375f;
    float y = r * 0.2126729f + g * 0.7151522f + b * 0.0721750f;
    float z = r * 0.0193339f + g * 0.1191920f + b * 0.9503041f;

    // XYZ to Lab (D65 reference white: X=0.95047, Y=1.0, Z=1.08883)
    auto f = [](float t) -> float {
        const float delta = 6.0f / 29.0f;
        return (t > delta * delta * delta) ? std::cbrt(t) : (t / (3.0f * delta * delta) + 4.0f / 29.0f);
    };

    float fx = f(x / 0.95047f);
    float fy = f(y / 1.0f);
    float fz = f(z / 1.08883f);

    ColorLab lab;
    lab.l = 116.0f * fy - 16.0f;
    lab.a = 500.0f * (fx - fy);
    lab.b = 200.0f * (fy - fz);

    return lab;
}

ColorRGB ColorLab::ToRGB() const noexcept {
    float l = l;
    float a = a;
    float b = b;

    float fy = (l + 16.0f) / 116.0f;
    float fx = a / 500.0f + fy;
    float fz = fy - b / 200.0f;

    auto finv = [](float t) -> float {
        const float delta = 6.0f / 29.0f;
        float t3 = t * t * t;
        return (t3 > delta * delta * delta) ? t3 : 3.0f * delta * delta * (t - 4.0f / 29.0f);
    };

    float x = 0.95047f * finv(fx);
    float y = 1.0f * finv(fy);
    float z = 1.08883f * finv(fz);

    // XYZ to linear RGB
    float r = x * 3.2404542f + y * -1.5371385f + z * -0.4985314f;
    float g = x * -0.9692660f + y * 1.8760108f + z * 0.0415560f;
    float b_ = x * 0.0556434f + y * -0.2040259f + z * 1.0572252f;

    // Linear RGB to sRGB
    auto toSRGB = [](float c) -> float {
        if (c <= 0.0031308f) return 12.92f * c;
        return 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
    };

    r = std::clamp(toSRGB(r), 0.0f, 1.0f);
    g = std::clamp(toSRGB(g), 0.0f, 1.0f);
    b_ = std::clamp(toSRGB(b_), 0.0f, 1.0f);

    return ColorRGB{
        static_cast<uint8_t>(r * 255.0f),
        static_cast<uint8_t>(g * 255.0f),
        static_cast<uint8_t>(b_ * 255.0f)
    };
}

// Color distance in Lab space (perceptual)
float ColorDistanceLab(const ColorLab& a, const ColorLab& b) noexcept {
    float dl = a.l - b.l;
    float da = a.a - b.a;
    float db = a.b - b.b;
    return std::sqrt(dl * dl + da * da + db * db);
}

// Color distance in HSV space
float ColorDistanceHSV(const ColorHSV& a, const ColorHSV& b) noexcept {
    float dh = std::abs(a.h - b.h);
    if (dh > 180.0f) dh = 360.0f - dh;
    dh /= 180.0f;  // Normalize to 0-1

    float ds = std::abs(a.s - b.s);
    float dv = std::abs(a.v - b.v);

    return std::sqrt(dh * dh + ds * ds + dv * dv);
}

// Interpolate colors in Lab space for perceptual uniformity
ColorRGB ColorLerpLab(const ColorRGB& a, const ColorRGB& b, float t) noexcept {
    ColorLab labA = ColorLab::FromRGB(a);
    ColorLab labB = ColorLab::FromRGB(b);

    ColorLab result;
    result.l = labA.l + (labB.l - labA.l) * t;
    result.a = labA.a + (labB.a - labA.a) * t;
    result.b = labA.b + (labB.b - labA.b) * t;

    return result.ToRGB();
}

// Interpolate colors in HSV space
ColorRGB ColorLerpHSV(const ColorRGB& a, const ColorRGB& b, float t) noexcept {
    ColorHSV hsvA = ColorHSV::FromRGB(a);
    ColorHSV hsvB = ColorHSV::FromRGB(b);

    // Handle hue wrap-around
    float dh = hsvB.h - hsvA.h;
    if (dh > 180.0f) dh -= 360.0f;
    if (dh < -180.0f) dh += 360.0f;

    ColorHSV result;
    result.h = hsvA.h + dh * t;
    result.s = hsvA.s + (hsvB.s - hsvA.s) * t;
    result.v = hsvA.v + (hsvB.v - hsvA.v) * t;

    // Normalize hue
    result.h = std::fmod(result.h, 360.0f);
    if (result.h < 0.0f) result.h += 360.0f;

    return result.ToRGB();
}

// Compute luminance (perceived brightness)
float ComputeLuminance(const ColorRGB& rgb) noexcept {
    return 0.2126f * (rgb.r / 255.0f) + 0.7152f * (rgb.g / 255.0f) + 0.0722f * (rgb.b / 255.0f);
}

// Compute saturation
float ComputeSaturation(const ColorRGB& rgb) noexcept {
    ColorHSV hsv = ColorHSV::FromRGB(rgb);
    return hsv.s;
}

// Check if color is near grayscale
bool IsNearGrayscale(const ColorRGB& rgb, float threshold) noexcept {
    return ComputeSaturation(rgb) < threshold;
}

// Clamp color values
ColorRGB ClampColor(const ColorRGB& color, float minVal, float maxVal) noexcept {
    return ColorRGB{
        static_cast<uint8_t>(std::clamp(color.r / 255.0f, minVal, maxVal) * 255.0f),
        static_cast<uint8_t>(std::clamp(color.g / 255.0f, minVal, maxVal) * 255.0f),
        static_cast<uint8_t>(std::clamp(color.b / 255.0f, minVal, maxVal) * 255.0f)
    };
}

// Apply gamma correction
ColorRGB ApplyGamma(const ColorRGB& color, float gamma) noexcept {
    auto correct = [gamma](uint8_t c) -> uint8_t {
        float v = c / 255.0f;
        v = std::pow(v, 1.0f / gamma);
        return static_cast<uint8_t>(std::clamp(v * 255.0f, 0.0f, 255.0f));
    };
    return ColorRGB{correct(color.r), correct(color.g), correct(color.b)};
}

} // namespace NitroLight::Core