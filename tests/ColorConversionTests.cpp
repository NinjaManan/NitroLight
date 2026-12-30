#include <gtest/gtest.h>
#include <NitroLight.Core.hpp>

using namespace NitroLight::Core;

TEST(ColorRGBTests, DefaultConstruction) {
    ColorRGB c;
    EXPECT_EQ(c.r, 0);
    EXPECT_EQ(c.g, 0);
    EXPECT_EQ(c.b, 0);
}

TEST(ColorRGBTests, Construction) {
    ColorRGB c(255, 128, 64);
    EXPECT_EQ(c.r, 255);
    EXPECT_EQ(c.g, 128);
    EXPECT_EQ(c.b, 64);
}

TEST(ColorRGBTests, Equality) {
    ColorRGB a(100, 150, 200);
    ColorRGB b(100, 150, 200);
    ColorRGB c(200, 150, 100);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a == c);
}

TEST(ColorRGBTests, FromFloat) {
    ColorRGB c = ColorRGB::FromFloat(1.0f, 0.5f, 0.0f);
    EXPECT_EQ(c.r, 255);
    EXPECT_EQ(c.g, 128);
    EXPECT_EQ(c.b, 0);
}

TEST(ColorRGBTests, FromFloatClamping) {
    ColorRGB c = ColorRGB::FromFloat(1.5f, -0.5f, 0.5f);
    EXPECT_EQ(c.r, 255);
    EXPECT_EQ(c.g, 0);
    EXPECT_EQ(c.b, 128);
}

TEST(ColorRGBTests, Lerp) {
    ColorRGB a(0, 0, 0);
    ColorRGB b(255, 255, 255);
    ColorRGB mid = ColorRGB::Lerp(a, b, 0.5f);
    EXPECT_EQ(mid.r, 127);
    EXPECT_EQ(mid.g, 127);
    EXPECT_EQ(mid.b, 127);
}

TEST(ColorHSVTests, FromRGB_Red) {
    ColorRGB red(255, 0, 0);
    ColorHSV hsv = ColorHSV::FromRGB(red);
    EXPECT_NEAR(hsv.h, 0.0f, 1.0f);
    EXPECT_NEAR(hsv.s, 1.0f, 0.01f);
    EXPECT_NEAR(hsv.v, 1.0f, 0.01f);
}

TEST(ColorHSVTests, FromRGB_Green) {
    ColorRGB green(0, 255, 0);
    ColorHSV hsv = ColorHSV::FromRGB(green);
    EXPECT_NEAR(hsv.h, 120.0f, 1.0f);
    EXPECT_NEAR(hsv.s, 1.0f, 0.01f);
    EXPECT_NEAR(hsv.v, 1.0f, 0.01f);
}

TEST(ColorHSVTests, FromRGB_Blue) {
    ColorRGB blue(0, 0, 255);
    ColorHSV hsv = ColorHSV::FromRGB(blue);
    EXPECT_NEAR(hsv.h, 240.0f, 1.0f);
    EXPECT_NEAR(hsv.s, 1.0f, 0.01f);
    EXPECT_NEAR(hsv.v, 1.0f, 0.01f);
}

TEST(ColorHSVTests, FromRGB_Gray) {
    ColorRGB gray(128, 128, 128);
    ColorHSV hsv = ColorHSV::FromRGB(gray);
    EXPECT_NEAR(hsv.s, 0.0f, 0.01f);
    EXPECT_NEAR(hsv.v, 128.0f / 255.0f, 0.01f);
}

TEST(ColorHSVTests, ToRGB) {
    ColorHSV hsv(0.0f, 1.0f, 1.0f);
    ColorRGB rgb = hsv.ToRGB();
    EXPECT_EQ(rgb.r, 255);
    EXPECT_EQ(rgb.g, 0);
    EXPECT_EQ(rgb.b, 0);
}

TEST(ColorHSVTests, RoundTrip) {
    ColorRGB original(200, 100, 50);
    ColorHSV hsv = ColorHSV::FromRGB(original);
    ColorRGB result = hsv.ToRGB();

    // Allow small rounding errors
    EXPECT_NEAR(result.r, original.r, 2);
    EXPECT_NEAR(result.g, original.g, 2);
    EXPECT_NEAR(result.b, original.b, 2);
}

TEST(ColorLabTests, FromRGB_Red) {
    ColorRGB red(255, 0, 0);
    ColorLab lab = ColorLab::FromRGB(red);
    EXPECT_GT(lab.l, 0.0f);
    EXPECT_GT(lab.a, 0.0f);
}

TEST(ColorLabTests, RoundTrip) {
    ColorRGB original(150, 100, 200);
    ColorLab lab = ColorLab::FromRGB(original);
    ColorRGB result = lab.ToRGB();

    EXPECT_NEAR(result.r, original.r, 3);
    EXPECT_NEAR(result.g, original.g, 3);
    EXPECT_NEAR(result.b, original.b, 3);
}

TEST(ColorLabTests, Distance) {
    ColorLab a(50.0f, 0.0f, 0.0f);
    ColorLab b(50.0f, 50.0f, 0.0f);
    float dist = ColorDistanceLab(a, b);
    EXPECT_NEAR(dist, 50.0f, 0.1f);
}

TEST(ColorConversionTests, ComputeLuminance) {
    ColorRGB white(255, 255, 255);
    ColorRGB black(0, 0, 0);
    ColorRGB gray(128, 128, 128);

    EXPECT_NEAR(ComputeLuminance(white), 1.0f, 0.01f);
    EXPECT_NEAR(ComputeLuminance(black), 0.0f, 0.01f);
    EXPECT_NEAR(ComputeLuminance(gray), 128.0f / 255.0f, 0.01f);
}

TEST(ColorConversionTests, ComputeSaturation) {
    ColorRGB red(255, 0, 0);
    ColorRGB gray(128, 128, 128);

    EXPECT_NEAR(ComputeSaturation(red), 1.0f, 0.01f);
    EXPECT_NEAR(ComputeSaturation(gray), 0.0f, 0.01f);
}

TEST(ColorConversionTests, IsNearGrayscale) {
    ColorRGB gray(128, 128, 128);
    ColorRGB red(255, 0, 0);
    ColorRGB nearGray(130, 128, 127);

    EXPECT_TRUE(IsNearGrayscale(gray));
    EXPECT_FALSE(IsNearGrayscale(red));
    EXPECT_TRUE(IsNearGrayscale(nearGray, 0.05f));
}

TEST(ColorConversionTests, ClampColor) {
    ColorRGB over(300, 300, 300); // Will be clamped in constructor but test the function
    ColorRGB clamped = ClampColor(ColorRGB(255, 255, 255), 0.2f, 0.8f);
    EXPECT_EQ(clamped.r, 204); // 0.8 * 255
    EXPECT_EQ(clamped.g, 204);
    EXPECT_EQ(clamped.b, 204);
}

TEST(ColorConversionTests, ApplyGamma) {
    ColorRGB linear(128, 128, 128);
    ColorRGB gamma = ApplyGamma(linear, 2.2f);
    // 0.5^2.2 ≈ 0.217, so 0.217 * 255 ≈ 55
    EXPECT_NEAR(gamma.r, 55, 5);
    EXPECT_NEAR(gamma.g, 55, 5);
    EXPECT_NEAR(gamma.b, 55, 5);
}

TEST(ColorConversionTests, ColorLerpLab) {
    ColorRGB red(255, 0, 0);
    ColorRGB blue(0, 0, 255);
    ColorRGB mid = ColorLerpLab(red, blue, 0.5f);
    // In Lab space, midpoint of red and blue should be purple-ish
    EXPECT_GT(mid.r, 0);
    EXPECT_GT(mid.b, 0);
}

TEST(MonitorInfoTests, DefaultConstruction) {
    MonitorInfo m;
    EXPECT_EQ(m.id, 0);
    EXPECT_EQ(m.width, 0);
    EXPECT_EQ(m.height, 0);
    EXPECT_FALSE(m.isPrimary);
}

TEST(CaptureFrameTests, Construction) {
    CaptureFrame frame(1920, 1080);
    EXPECT_EQ(frame.width, 1920);
    EXPECT_EQ(frame.height, 1080);
    EXPECT_EQ(frame.stride, 1920 * 4);
    EXPECT_EQ(frame.data.size(), 1920 * 1080 * 4);
    EXPECT_TRUE(frame.IsValid());
}

TEST(CaptureFrameTests, GetScanline) {
    CaptureFrame frame(4, 4);
    uint8_t* line0 = frame.GetScanline(0);
    uint8_t* line1 = frame.GetScanline(1);
    EXPECT_EQ(line1 - line0, frame.stride);
}

TEST(ProfileTests, DefaultConstruction) {
    Profile p;
    EXPECT_TRUE(p.enabled);
    EXPECT_EQ(p.mode, LightingMode::AmbientSync);
    EXPECT_EQ(p.algorithm, ColorAlgorithm::DominantColor);
}

TEST(ProfileTests, NamedConstruction) {
    Profile p("test-id", "Test Profile");
    EXPECT_EQ(p.id, "test-id");
    EXPECT_EQ(p.name, "Test Profile");
}

TEST(AppConfigTests, DefaultProfiles) {
    AppConfig config;
    EXPECT_EQ(config.profiles.size(), 5);

    auto defaultProfile = std::find_if(config.profiles.begin(), config.profiles.end(),
        [](const Profile& p) { return p.id == "default"; });
    EXPECT_NE(defaultProfile, config.profiles.end());

    auto gamingProfile = std::find_if(config.profiles.begin(), config.profiles.end(),
        [](const Profile& p) { return p.id == "gaming"; });
    EXPECT_NE(gamingProfile, config.profiles.end());
    EXPECT_EQ(gamingProfile->mode, LightingMode::Gaming);
}