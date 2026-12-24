// uses-cert: stamp-file GOLD E590-A560-5503-C54E
/// @file
/// The name of the safe access point, from the softAP MAC.
#include <gtest/gtest.h>

#include "boot_shell/idf_safe_ap_name.hpp"
#include "fake_esp_mac_api.hpp"

namespace {

using boot_shell_test::FakeEspMacApi;

// uses-cert: stamp GOLD 8EB7-DF20-D7A6-3FBF
TEST(IdfSafeApName, EndsWithTheLastTwoBytesInUpperHex)
{
    FakeEspMacApi mac;
    const boot_shell::IdfSafeApName safeAp{mac};

    EXPECT_EQ(safeAp.name()->text(), "DigiRadio-SAFE-0A0F");

    mac.mac = core::MacAddress{boot_shell_test::kLetterMac};
    EXPECT_EQ(safeAp.name()->text(), "DigiRadio-SAFE-ABCD");
}

// uses-cert: stamp GOLD DA87-0B4C-854E-1BA1
TEST(IdfSafeApName, AFailedReadIsUnavailable)
{
    FakeEspMacApi mac;
    mac.mac = std::unexpected(boot_shell_test::kMacFailure);
    const boot_shell::IdfSafeApName safeAp{mac};

    EXPECT_EQ(safeAp.name().error(), api::PortFailure::Unavailable);
}

}  // namespace
