// uses-cert: stamp-file GOLD 5F96-9630-E975-5DE8
/// @file
/// The station address over a fake station.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "boot_shell/wifi_station_address.hpp"
#include "release_shell_test_constants.hpp"

namespace {

/// A station whose address is the text the test chose.
// uses-cert: stamp GOLD 800F-B9DB-A6B4-0EC2
class TextStation final : public boot::IWifi {
public:
    /// The address answered.
    std::string text;

    /// Accepts the request.
    // uses-cert: stamp GOLD 62F2-F7FC-EA77-94AC
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }

    /// True while there is an address.
    // uses-cert: stamp GOLD 751C-D55C-FEA2-10F4
    [[nodiscard]] bool isConnected() const override { return !text.empty(); }

    /// The chosen text.
    // uses-cert: stamp GOLD 52C2-06A4-006C-16A4
    [[nodiscard]] std::string ipAddress() const override { return text; }
};

// uses-cert: stamp GOLD BF04-3BFF-6D1E-BCBE
struct Rig {
    TextStation station;
    boot_shell::WifiStationAddress address{station};
};

}  // namespace

// uses-cert: stamp GOLD 9804-1AEF-F56E-8E88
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

// uses-cert: stamp GOLD FB52-15DC-8830-8708
TEST(WifiStationAddress, NoAddressIsNothing)
{
    Rig rig;

    const auto address = rig.address.address();

    ASSERT_TRUE(address.has_value());
    EXPECT_FALSE(address->has_value());
}

// uses-cert: stamp GOLD 098B-2A89-B714-2C6E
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
