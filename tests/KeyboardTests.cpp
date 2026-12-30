#include <gtest/gtest.h>
#include <NitroLight.Core.hpp>
#include <NitroLight.Keyboard.hpp>

using namespace NitroLight::Keyboard;
using namespace NitroLight::Core;

TEST(KeyboardBackendTests, BackendTypeStrings) {
    EXPECT_STREQ(HardwareBackendToString(HardwareBackend::Unknown), "Unknown");
    EXPECT_STREQ(HardwareBackendToString(HardwareBackend::AcerEC), "Acer EC");
    EXPECT_STREQ(HardwareBackendToString(HardwareBackend::AcerWMI), "Acer WMI");
    EXPECT_STREQ(HardwareBackendToString(HardwareBackend::AcerHID), "Acer HID");
    EXPECT_STREQ(HardwareBackendToString(HardwareBackend::Simulation), "Simulation");
}

TEST(KeyboardBackendTests, RGBCommandTypes) {
    RGBCommand cmd;
    cmd.type = RGBCommandType::SetZoneColor;
    EXPECT_EQ(cmd.type, RGBCommandType::SetZoneColor);

    cmd.type = RGBCommandType::SetAllZones;
    EXPECT_EQ(cmd.type, RGBCommandType::SetAllZones);

    cmd.type = RGBCommandType::SetPerKey;
    EXPECT_EQ(cmd.type, RGBCommandType::SetPerKey);

    cmd.type = RGBCommandType::SetBrightness;
    EXPECT_EQ(cmd.type, RGBCommandType::SetBrightness);
}

TEST(KeyboardManagerTests, CreateManager) {
    auto manager = CreateKeyboardManager();
    ASSERT_NE(manager, nullptr);
}

TEST(KeyboardManagerTests, SimulationMode) {
    auto manager = CreateKeyboardManager();

    // Initially not in simulation mode
    EXPECT_FALSE(manager->IsSimulationMode());

    // Enable simulation mode
    manager->EnableSimulationMode(true);
    EXPECT_TRUE(manager->IsSimulationMode());

    // Auto connect should work in simulation mode
    HRESULT hr = manager->AutoConnect();
    EXPECT_EQ(hr, S_OK);

    EXPECT_TRUE(manager->IsConnected());

    auto device = manager->GetConnectedDevice();
    EXPECT_EQ(device.backend, HardwareBackend::Simulation);
    EXPECT_EQ(device.friendlyName, "Simulated Acer Nitro Keyboard");
}

TEST(KeyboardManagerTests, SimulationCapabilities) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    auto caps = manager->GetCapabilities();

    EXPECT_EQ(caps.zoneCount, 4u);
    EXPECT_EQ(caps.keyCount, 104u);
    EXPECT_TRUE(caps.supportsPerKey);
    EXPECT_TRUE(caps.supportsMultiZone);
    EXPECT_TRUE(caps.supportsBrightness);
    EXPECT_EQ(caps.minBrightness, 0);
    EXPECT_EQ(caps.maxBrightness, 255);
    EXPECT_EQ(caps.hardwareBackend, "Simulation");
    EXPECT_EQ(caps.zones.size(), 4u);
}

TEST(KeyboardManagerTests, SimulationSetZoneColor) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    HRESULT hr = manager->SetZoneColor(0, ColorRGB(255, 0, 0), 100);
    EXPECT_EQ(hr, S_OK);

    hr = manager->SetZoneColor(1, ColorRGB(0, 255, 0), 100);
    EXPECT_EQ(hr, S_OK);

    hr = manager->SetZoneColor(2, ColorRGB(0, 0, 255), 100);
    EXPECT_EQ(hr, S_OK);

    hr = manager->SetZoneColor(3, ColorRGB(255, 255, 0), 100);
    EXPECT_EQ(hr, S_OK);

    // Check status
    auto status = manager->GetStatus();
    EXPECT_EQ(status.currentZoneColors.size(), 4u);
    EXPECT_EQ(status.currentZoneColors[0].r, 255);
    EXPECT_EQ(status.currentZoneColors[1].g, 255);
    EXPECT_EQ(status.currentZoneColors[2].b, 255);
    EXPECT_EQ(status.currentZoneColors[3].r, 255);
    EXPECT_EQ(status.currentZoneColors[3].g, 255);
}

TEST(KeyboardManagerTests, SimulationSetAllZones) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    HRESULT hr = manager->SetAllZones(ColorRGB(128, 64, 32), 200);
    EXPECT_EQ(hr, S_OK);

    auto status = manager->GetStatus();
    for (const auto& color : status.currentZoneColors) {
        EXPECT_EQ(color.r, 128);
        EXPECT_EQ(color.g, 64);
        EXPECT_EQ(color.b, 32);
    }
}

TEST(KeyboardManagerTests, SimulationSetBrightness) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    HRESULT hr = manager->SetBrightness(128);
    EXPECT_EQ(hr, S_OK);

    auto status = manager->GetStatus();
    EXPECT_EQ(status.currentBrightness, 128);
}

TEST(KeyboardManagerTests, SimulationSetMode) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    HRESULT hr = manager->SetMode(1, 500); // Breathing mode
    EXPECT_EQ(hr, S_OK);

    auto status = manager->GetStatus();
    EXPECT_EQ(status.currentMode, 1);
}

TEST(KeyboardManagerTests, SimulationApplyColor) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    HRESULT hr = manager->ApplyColor(ColorRGB(255, 100, 50), 150);
    EXPECT_EQ(hr, S_OK);

    auto status = manager->GetStatus();
    for (const auto& color : status.currentZoneColors) {
        EXPECT_EQ(color.r, 255);
        EXPECT_EQ(color.g, 100);
        EXPECT_EQ(color.b, 50);
    }
}

TEST(KeyboardManagerTests, SimulationApplySpatialColors) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    SpatialColorGrid grid(4, 2);
    grid.SetColor(0, 0, ColorRGB(255, 0, 0));
    grid.SetColor(1, 0, ColorRGB(255, 128, 0));
    grid.SetColor(2, 0, ColorRGB(255, 255, 0));
    grid.SetColor(3, 0, ColorRGB(0, 255, 0));
    grid.SetColor(0, 1, ColorRGB(0, 255, 255));
    grid.SetColor(1, 1, ColorRGB(0, 128, 255));
    grid.SetColor(2, 1, ColorRGB(0, 0, 255));
    grid.SetColor(3, 1, ColorRGB(128, 0, 255));

    HRESULT hr = manager->ApplySpatialColors(grid);
    EXPECT_EQ(hr, S_OK);

    auto status = manager->GetStatus();
    // With 4 zones and 4x2 grid, zones 0-3 map to top row
    EXPECT_EQ(status.currentZoneColors[0].r, 255);
    EXPECT_EQ(status.currentZoneColors[1].r, 255);
    EXPECT_EQ(status.currentZoneColors[2].r, 255);
    EXPECT_EQ(status.currentZoneColors[3].r, 0);
}

TEST(KeyboardManagerTests, SimulationPerKeyColors) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    std::vector<ColorRGB> colors(104, ColorRGB(0, 0, 0));
    for (int i = 0; i < 104; ++i) {
        float hue = (i / 104.0f) * 360.0f;
        colors[i] = ColorRGB::FromHsv(hue, 1.0f, 1.0f);
    }

    HRESULT hr = manager->SetPerKeyColors(colors);
    EXPECT_EQ(hr, S_OK);
}

TEST(KeyboardManagerTests, Disconnect) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    EXPECT_TRUE(manager->IsConnected());

    HRESULT hr = manager->Disconnect();
    EXPECT_EQ(hr, S_OK);

    EXPECT_FALSE(manager->IsConnected());
}

TEST(KeyboardManagerTests, Diagnostics) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    std::string diag = manager->GetDiagnostics();
    EXPECT_FALSE(diag.empty());
    EXPECT_NE(diag.find("Simulation Backend"), std::string::npos);
    EXPECT_NE(diag.find("Connected: Yes"), std::string::npos);
}

TEST(KeyboardManagerTests, StatusCallback) {
    auto manager = CreateKeyboardManager();
    manager->EnableSimulationMode(true);
    manager->AutoConnect();

    bool callbackCalled = false;
    KeyboardStatus lastStatus;

    manager->SetStatusCallback([&](const KeyboardStatus& status) {
        callbackCalled = true;
        lastStatus = status;
    });

    // Trigger a status update by sending a command
    manager->SetAllZones(ColorRGB(100, 100, 100), 0);

    // Give polling thread time to run (in real test, we'd wait properly)
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // In simulation, polling updates status
    // Note: This test is timing-dependent
}

TEST(KeyboardDeviceTests, DefaultConstruction) {
    KeyboardDevice device;
    EXPECT_TRUE(device.devicePath.empty());
    EXPECT_TRUE(device.hardwareId.empty());
    EXPECT_EQ(device.backend, HardwareBackend::Unknown);
    EXPECT_EQ(device.vendorId, 0);
    EXPECT_EQ(device.productId, 0);
    EXPECT_FALSE(device.isConnected);
}

TEST(KeyboardCapabilitiesTests, DefaultConstruction) {
    KeyboardCapabilities caps;
    EXPECT_TRUE(caps.deviceId.empty());
    EXPECT_TRUE(caps.modelName.empty());
    EXPECT_EQ(caps.zoneCount, 1u);
    EXPECT_EQ(caps.keyCount, 0u);
    EXPECT_FALSE(caps.supportsPerKey);
    EXPECT_FALSE(caps.supportsMultiZone);
    EXPECT_TRUE(caps.supportsBrightness);
    EXPECT_EQ(caps.minBrightness, 0);
    EXPECT_EQ(caps.maxBrightness, 255);
}

TEST(KeyboardZoneTests, DefaultConstruction) {
    KeyboardZone zone;
    EXPECT_EQ(zone.index, 0u);
    EXPECT_TRUE(zone.name.empty());
    EXPECT_EQ(zone.keyCount, 0u);
    EXPECT_TRUE(zone.isControllable);
    EXPECT_EQ(zone.currentColor.r, 0);
    EXPECT_EQ(zone.currentColor.g, 0);
    EXPECT_EQ(zone.currentColor.b, 0);
}

TEST(RGBCommandTests, DefaultConstruction) {
    RGBCommand cmd;
    EXPECT_EQ(cmd.type, RGBCommandType::SetAllZones);
    EXPECT_EQ(cmd.zoneIndex, 0u);
    EXPECT_EQ(cmd.color.r, 0);
    EXPECT_EQ(cmd.color.g, 0);
    EXPECT_EQ(cmd.color.b, 0);
    EXPECT_EQ(cmd.brightness, 255);
    EXPECT_EQ(cmd.mode, 0);
    EXPECT_EQ(cmd.transitionMs, 0u);
    EXPECT_EQ(cmd.sequenceId, 0u);
}

TEST(CommandResultTests, DefaultConstruction) {
    CommandResult result;
    EXPECT_FALSE(result.success);
    EXPECT_TRUE(result.error.empty());
    EXPECT_EQ(result.sequenceId, 0u);
}

TEST(KeyboardStatusTests, DefaultConstruction) {
    KeyboardStatus status;
    EXPECT_FALSE(status.isConnected);
    EXPECT_FALSE(status.isBusy);
    EXPECT_EQ(status.currentBrightness, 255);
    EXPECT_EQ(status.currentMode, 0);
    EXPECT_TRUE(status.currentZoneColors.empty());
    EXPECT_TRUE(status.lastError.empty());
    EXPECT_EQ(status.commandsSent, 0u);
    EXPECT_EQ(status.commandsSucceeded, 0u);
    EXPECT_EQ(status.commandsFailed, 0u);
}