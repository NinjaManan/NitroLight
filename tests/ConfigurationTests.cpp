#include <gtest/gtest.h>
#include <NitroLight.Core.hpp>
#include <filesystem>
#include <fstream>

using namespace NitroLight::Core;
namespace fs = std::filesystem;

TEST(ConfigurationManagerTests, DefaultConfig) {
    AppConfig config;
    EXPECT_EQ(config.version, VERSION_STRING);
    EXPECT_EQ(config.activeProfileId, "default");
    EXPECT_FALSE(config.startMinimized);
    EXPECT_FALSE(config.startWithWindows);
    EXPECT_TRUE(config.minimizeToTray);
    EXPECT_TRUE(config.enableLogging);
    EXPECT_EQ(config.logLevel, 2);
    EXPECT_EQ(config.profiles.size(), 5);
}

TEST(ConfigurationManagerTests, ProfileCreation) {
    Profile p("test-id", "Test Profile");
    EXPECT_EQ(p.id, "test-id");
    EXPECT_EQ(p.name, "Test Profile");
    EXPECT_EQ(p.mode, LightingMode::AmbientSync);
    EXPECT_EQ(p.algorithm, ColorAlgorithm::DominantColor);
    EXPECT_TRUE(p.enabled);
}

TEST(ConfigurationManagerTests, ProfileClone) {
    Profile original("original", "Original");
    original.mode = LightingMode::Gaming;
    original.intensity = 1.5f;
    original.brightness = 0.8f;

    Profile clone = original.Clone();

    EXPECT_NE(clone.id, original.id);
    EXPECT_EQ(clone.name, "Original (Copy)");
    EXPECT_EQ(clone.mode, LightingMode::Gaming);
    EXPECT_EQ(clone.intensity, 1.5f);
    EXPECT_EQ(clone.brightness, 0.8f);
}

TEST(ConfigurationTests, JSONSerialization_ColorRGB) {
    ColorRGB color(100, 150, 200);
    Json::Value json = JsonUtil::ToJson(color);

    EXPECT_EQ(json["r"].asInt(), 100);
    EXPECT_EQ(json["g"].asInt(), 150);
    EXPECT_EQ(json["b"].asInt(), 200);

    ColorRGB parsed;
    EXPECT_TRUE(JsonUtil::FromJson(json, parsed));
    EXPECT_EQ(parsed.r, 100);
    EXPECT_EQ(parsed.g, 150);
    EXPECT_EQ(parsed.b, 200);
}

TEST(ConfigurationTests, JSONSerialization_Profile) {
    Profile profile("test-id", "Test Profile");
    profile.mode = LightingMode::Cinematic;
    profile.algorithm = ColorAlgorithm::LabAnalysis;
    profile.intensity = 1.2f;
    profile.brightness = 0.9f;
    profile.staticColor = ColorRGB(255, 128, 64);

    Json::Value json = JsonUtil::ToJson(profile);

    EXPECT_EQ(json["id"].asString(), "test-id");
    EXPECT_EQ(json["name"].asString(), "Test Profile");
    EXPECT_EQ(json["mode"].asInt(), static_cast<int>(LightingMode::Cinematic));
    EXPECT_EQ(json["algorithm"].asInt(), static_cast<int>(ColorAlgorithm::LabAnalysis));
    EXPECT_NEAR(json["intensity"].asFloat(), 1.2f, 0.01f);
    EXPECT_NEAR(json["brightness"].asFloat(), 0.9f, 0.01f);
    EXPECT_EQ(json["staticColor"]["r"].asInt(), 255);
    EXPECT_EQ(json["staticColor"]["g"].asInt(), 128);
    EXPECT_EQ(json["staticColor"]["b"].asInt(), 64);

    Profile parsed;
    EXPECT_TRUE(JsonUtil::FromJson(json, parsed));
    EXPECT_EQ(parsed.id, "test-id");
    EXPECT_EQ(parsed.name, "Test Profile");
    EXPECT_EQ(parsed.mode, LightingMode::Cinematic);
    EXPECT_EQ(parsed.algorithm, ColorAlgorithm::LabAnalysis);
    EXPECT_NEAR(parsed.intensity, 1.2f, 0.01f);
    EXPECT_NEAR(parsed.brightness, 0.9f, 0.01f);
    EXPECT_EQ(parsed.staticColor.r, 255);
    EXPECT_EQ(parsed.staticColor.g, 128);
    EXPECT_EQ(parsed.staticColor.b, 64);
}

TEST(ConfigurationTests, JSONSerialization_MonitorInfo) {
    MonitorInfo monitor;
    monitor.id = 1;
    monitor.name = L"Test Monitor";
    monitor.deviceName = L"DISPLAY1";
    monitor.x = 0;
    monitor.y = 0;
    monitor.width = 1920;
    monitor.height = 1080;
    monitor.refreshRate = 144;
    monitor.isPrimary = true;
    monitor.isHDR = false;

    Json::Value json = JsonUtil::ToJson(monitor);

    EXPECT_EQ(json["id"].asUInt(), 1u);
    EXPECT_EQ(json["width"].asUInt(), 1920u);
    EXPECT_EQ(json["height"].asUInt(), 1080u);
    EXPECT_EQ(json["refreshRate"].asUInt(), 144u);
    EXPECT_TRUE(json["isPrimary"].asBool());
    EXPECT_FALSE(json["isHDR"].asBool());

    MonitorInfo parsed;
    EXPECT_TRUE(JsonUtil::FromJson(json, parsed));
    EXPECT_EQ(parsed.id, 1u);
    EXPECT_EQ(parsed.width, 1920u);
    EXPECT_EQ(parsed.height, 1080u);
    EXPECT_EQ(parsed.refreshRate, 144u);
    EXPECT_TRUE(parsed.isPrimary);
    EXPECT_FALSE(parsed.isHDR);
}

TEST(ConfigurationTests, JSONSerialization_KeyboardCapabilities) {
    KeyboardCapabilities caps;
    caps.deviceId = "TEST_DEVICE";
    caps.modelName = "Test Keyboard";
    caps.zoneCount = 4;
    caps.keyCount = 104;
    caps.supportsPerKey = false;
    caps.supportsMultiZone = true;
    caps.supportsBrightness = true;
    caps.hardwareBackend = "TestBackend";

    KeyboardZone zone;
    zone.index = 0;
    zone.name = "Zone 1";
    zone.keyCount = 25;
    zone.isControllable = true;
    caps.zones.push_back(zone);

    Json::Value json = JsonUtil::ToJson(caps);

    EXPECT_EQ(json["deviceId"].asString(), "TEST_DEVICE");
    EXPECT_EQ(json["modelName"].asString(), "Test Keyboard");
    EXPECT_EQ(json["zoneCount"].asUInt(), 4u);
    EXPECT_EQ(json["keyCount"].asUInt(), 104u);
    EXPECT_FALSE(json["supportsPerKey"].asBool());
    EXPECT_TRUE(json["supportsMultiZone"].asBool());
    EXPECT_EQ(json["hardwareBackend"].asString(), "TestBackend");
    EXPECT_EQ(json["zones"].size(), 1u);

    KeyboardCapabilities parsed;
    EXPECT_TRUE(JsonUtil::FromJson(json, parsed));
    EXPECT_EQ(parsed.deviceId, "TEST_DEVICE");
    EXPECT_EQ(parsed.modelName, "Test Keyboard");
    EXPECT_EQ(parsed.zoneCount, 4u);
    EXPECT_EQ(parsed.zones.size(), 1u);
}

TEST(ConfigurationTests, JSONSerialization_AppConfig) {
    AppConfig config;
    config.activeProfileId = "gaming";
    config.startMinimized = true;
    config.startWithWindows = true;

    Json::Value json = JsonUtil::ToJson(config);

    EXPECT_EQ(json["version"].asString(), VERSION_STRING);
    EXPECT_EQ(json["activeProfileId"].asString(), "gaming");
    EXPECT_TRUE(json["startMinimized"].asBool());
    EXPECT_TRUE(json["startWithWindows"].asBool());
    EXPECT_EQ(json["profiles"].size(), 5u);

    AppConfig parsed;
    EXPECT_TRUE(JsonUtil::FromJson(json, parsed));
    EXPECT_EQ(parsed.activeProfileId, "gaming");
    EXPECT_TRUE(parsed.startMinimized);
    EXPECT_TRUE(parsed.startWithWindows);
    EXPECT_EQ(parsed.profiles.size(), 5u);
}

TEST(ConfigurationManagerTests, SaveAndLoad) {
    // Create a temporary config file
    fs::path tempDir = fs::temp_directory_path() / "NitroLightTest";
    fs::create_directories(tempDir);
    fs::path configPath = tempDir / "test_config.json";

    // Create config
    AppConfig original;
    original.activeProfileId = "movies";
    original.startMinimized = true;
    original.globalCaptureFps = 60;

    // Manually save using JSON utility
    Json::Value json = JsonUtil::ToJson(original);
    std::ofstream file(configPath);
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "  ";
    std::unique_ptr<Json::StreamWriter> jsonWriter(writer.newStreamWriter());
    jsonWriter->write(json, &file);
    file.close();

    // Load using ConfigurationManager logic
    std::ifstream loadFile(configPath);
    Json::Value loadedJson;
    Json::CharReaderBuilder builder;
    std::string errors;
    Json::parseFromStream(builder, loadFile, &loadedJson, &errors);
    loadFile.close();

    EXPECT_TRUE(errors.empty());

    AppConfig loaded;
    EXPECT_TRUE(JsonUtil::FromJson(loadedJson, loaded));

    EXPECT_EQ(loaded.activeProfileId, "movies");
    EXPECT_TRUE(loaded.startMinimized);
    EXPECT_EQ(loaded.globalCaptureFps, 60u);

    // Cleanup
    fs::remove_all(tempDir);
}

TEST(ConfigurationManagerTests, MissingConfigFile) {
    ConfigurationManager mgr;
    // Config path should be valid
    EXPECT_FALSE(mgr.GetConfigPath().empty());
}

TEST(ConfigurationTests, LightingModeStrings) {
    EXPECT_STREQ(LightingModeToString(LightingMode::Off), "Off");
    EXPECT_STREQ(LightingModeToString(LightingMode::AmbientSync), "Ambient Sync");
    EXPECT_STREQ(LightingModeToString(LightingMode::Gaming), "Gaming");
    EXPECT_STREQ(LightingModeToString(LightingMode::Static), "Static");

    EXPECT_EQ(LightingModeFromString("Off"), LightingMode::Off);
    EXPECT_EQ(LightingModeFromString("AmbientSync"), LightingMode::AmbientSync);
    EXPECT_EQ(LightingModeFromString("Gaming"), LightingMode::Gaming);
    EXPECT_EQ(LightingModeFromString("Invalid"), LightingMode::Off);
}

TEST(ConfigurationTests, ColorAlgorithmStrings) {
    EXPECT_STREQ(ColorAlgorithmToString(ColorAlgorithm::WeightedAverage), "Weighted Average");
    EXPECT_STREQ(ColorAlgorithmToString(ColorAlgorithm::HSVAnalysis), "HSV Analysis");
    EXPECT_STREQ(ColorAlgorithmToString(ColorAlgorithm::LabAnalysis), "CIELAB Analysis");
    EXPECT_STREQ(ColorAlgorithmToString(ColorAlgorithm::DominantColor), "Dominant Color");
}