// uses-cert: stamp-file GOLD 2EBD-4B3C-BD39-53AA
/// @file
/// The station address over a fake station.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "boot_shell/wifi_station_address.hpp"
#include "release_shell_test_constants.hpp"

namespace {

/// A station whose address is the text the test chose.
// uses-cert: stamp GOLD ECE8-F2FC-CAAF-0F33
class TextStation final : public boot::IWifi {
public:
    /// The address answered.
    std::string text;

    /// Accepts the request.
    // uses-cert: stamp GOLD EBAA-2CA0-A79E-BF33
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }

    /// True while there is an address.
    // uses-cert: stamp GOLD 4747-88F6-54BA-6188
    [[nodiscard]] bool isConnected() const override { return !text.empty(); }

    /// The chosen text.
    // uses-cert: stamp GOLD CCE5-EC2C-6EAF-02AB
    [[nodiscard]] std::string ipAddress() const override { return text; }
};

// uses-cert: stamp GOLD 3EE4-2629-ED42-EACA
struct Rig {
    TextStation station;
    boot_shell::WifiStationAddress address{station};
};

}  // namespace

// uses-cert: stamp GOLD 9AB6-277E-E6E4-AD9C
TEST(WifiStationAddress, ReadsTheDottedAddressInNetworkOrder)
{
    Rig rig;
    rig.station.text = "192.168.1.20";

    const auto address = rig.address.address();

    ASSERT_TRUE(address.has_value());
    ASSERT_TRUE(address->has_value());
    EXPECT_EQ(**address,
              core::Ipv4Address{boot_shell_test::kAddressBytes});
}

// uses-cert: stamp GOLD 372E-01C8-55D5-AE58
TEST(WifiStationAddress, NoAddressIsNothing)
{
    Rig rig;

    const auto address = rig.address.address();

    ASSERT_TRUE(address.has_value());
    EXPECT_FALSE(address->has_value());
}

// uses-cert: stamp GOLD 6954-E82B-9D5C-9134
TEST(WifiStationAddress, ATextThatIsNoAddressIsUnavailable)
{
    for (const char* text : {"192.168.1", "192.168.1.256", "192.168.1.20.1",
                             "192.168..1", "a.b.c.d", "192.168.1.-1",
                             "192.168.1.2 "}) {
        Rig rig;
        rig.station.text = text;

        const auto address = rig.address.address();

        ASSERT_FALSE(address.has_value()) << text;
        EXPECT_EQ(address.error(), api::PortFailure::Unavailable) << text;
    }
}
