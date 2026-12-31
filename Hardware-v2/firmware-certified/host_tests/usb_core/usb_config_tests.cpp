// uses-cert: stamp-file GOLD 6451-2319-18B8-3235
/// @file
/// Host tests of the configuration of esp_tinyusb in sdkconfig.defaults:
/// the values of the image that enumerated at 480 Mbit/s on board 2, the
/// CPU at its full clock, no TinyUSB log.

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "usb/usb_constants.hpp"

namespace {

/// The lines of sdkconfig.defaults of the firmware.
// uses-cert: stamp GOLD 6222-7F60-0512-59C5
std::vector<std::string> defaultsLines()
{
    std::ifstream file{DIGIRADIO_SDKCONFIG_DEFAULTS};
    std::vector<std::string> lines;
    for (std::string line; std::getline(file, line);) {
        lines.push_back(line);
    }
    return lines;
}

/// Whether the defaults hold this line, whole.
// uses-cert: stamp GOLD 16DD-1F96-1BCB-7A3D
bool holds(std::string_view line)
{
    const auto lines = defaultsLines();
    return std::ranges::find(lines, line) != lines.end();
}

/// Whether some line of the defaults begins with this text.
// uses-cert: stamp GOLD 381C-10F2-AF7D-0A97
bool anyStartsWith(std::string_view head)
{
    return std::ranges::any_of(defaultsLines(), [head](const auto& line) {
        return std::string_view{line}.starts_with(head);
    });
}

/// "CONFIG_<key>=<number>".
// uses-cert: stamp GOLD 80C9-5726-2BBC-205F
std::string numberLine(std::string_view key, std::size_t value)
{
    return std::string{key} + "=" + std::to_string(value);
}

/// "CONFIG_<key>="<text>"".
// uses-cert: stamp GOLD D7F0-E690-FB22-06EF
std::string textLine(std::string_view key, std::string_view value)
{
    return std::string{key} + "=\"" + std::string{value} + "\"";
}

}  // namespace

/// The file is there and is read.
// uses-cert: stamp GOLD B9DC-A8BE-CF5D-A141
TEST(UsbConfig, ReadsTheDefaults)
{
    EXPECT_FALSE(defaultsLines().empty());
}

/// The device asks for high speed, never full speed.
// uses-cert: stamp GOLD 2321-C014-C555-031E
TEST(UsbConfig, AsksForHighSpeedOnly)
{
    EXPECT_EQ(usb::kAskedSpeed, usb::UsbSpeed::High);
}

/// One serial port, with the buffers of the image of board 2.
// uses-cert: stamp GOLD F969-F88B-4AD6-458C
TEST(UsbConfig, OneSerialPortWithTheBuffersOfBoardTwo)
{
    EXPECT_TRUE(holds("CONFIG_TINYUSB_CDC_ENABLED=y"));
    EXPECT_TRUE(holds(numberLine("CONFIG_TINYUSB_CDC_COUNT", usb::kCdcPorts)));
    EXPECT_TRUE(holds(
        numberLine("CONFIG_TINYUSB_CDC_RX_BUFSIZE", usb::kCdcFifoBytes)));
    EXPECT_TRUE(holds(
        numberLine("CONFIG_TINYUSB_CDC_TX_BUFSIZE", usb::kCdcFifoBytes)));
}

/// The bulk endpoint of the serial port takes a whole high-speed packet.
// uses-cert: stamp GOLD 3E4A-1A03-FC1D-6703
TEST(UsbConfig, BulkEndpointTakesAHighSpeedPacket)
{
    EXPECT_TRUE(holds(numberLine("CONFIG_TINYUSB_CDC_EP_BUFSIZE",
                                 usb::kHighSpeedBulkBytes)));
}

/// The VID and PID of Espressif, and the name of the radio.
// uses-cert: stamp GOLD 9090-038F-70E9-8DF0
TEST(UsbConfig, EspressifIdsAndTheNameOfTheRadio)
{
    EXPECT_TRUE(holds("CONFIG_TINYUSB_DESC_USE_ESPRESSIF_VID=y"));
    EXPECT_TRUE(holds("CONFIG_TINYUSB_DESC_USE_DEFAULT_PID=y"));
    EXPECT_TRUE(holds(textLine("CONFIG_TINYUSB_DESC_MANUFACTURER_STRING",
                               usb::kUsbDeviceName)));
    EXPECT_TRUE(holds(textLine("CONFIG_TINYUSB_DESC_PRODUCT_STRING",
                               usb::kUsbDeviceName)));
    EXPECT_TRUE(holds(
        textLine("CONFIG_TINYUSB_DESC_CDC_STRING", usb::kUsbDeviceName)));
}

/// TinyUSB writes no log.
// uses-cert: stamp GOLD 1FB6-97BF-C3E7-094A
TEST(UsbConfig, TinyUsbWritesNoLog)
{
    EXPECT_TRUE(holds(numberLine("CONFIG_TINYUSB_DEBUG_LEVEL",
                                 usb::kTinyUsbLogLevel)));
}

/// The CPU stays at its default full clock: no power management and no
/// lower frequency (lesson N6 c, the CPU left at 40 MHz).
// uses-cert: stamp GOLD 8168-2D1E-27AC-F66E
TEST(UsbConfig, CpuStaysAtItsFullClock)
{
    EXPECT_FALSE(anyStartsWith("CONFIG_PM_ENABLE=y"));
    EXPECT_FALSE(anyStartsWith("CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ"));
}
