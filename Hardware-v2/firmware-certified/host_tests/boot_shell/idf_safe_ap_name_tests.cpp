// uses-cert: stamp-file GOLD 3A9B-B0DC-7D5C-9D01
/// @file
/// The name of the safe access point, from the softAP MAC.
#include <gtest/gtest.h>

#include "boot_shell/idf_safe_ap_name.hpp"
#include "fake_esp_mac_api.hpp"

namespace {

using boot_shell_test::FakeEspMacApi;

// uses-cert: stamp GOLD FC58-D367-D4CC-5970
TEST(IdfSafeApName, EndsWithTheLastTwoBytesInUpperHex)
{
    FakeEspMacApi mac;
    const boot_shell::IdfSafeApName safeAp{mac};

    EXPECT_EQ(safeAp.name()->text(), "DigiRadio-SAFE-0A0F");

    mac.mac = core::MacAddress{boot_shell_test::kLetterMac};
    EXPECT_EQ(safeAp.name()->text(), "DigiRadio-SAFE-ABCD");
}

// uses-cert: stamp GOLD D1B6-0AC3-B6E5-F51B
TEST(IdfSafeApName, AFailedReadIsUnavailable)
{
    FakeEspMacApi mac;
    mac.mac = std::unexpected(boot_shell_test::kMacFailure);
    const boot_shell::IdfSafeApName safeAp{mac};

    EXPECT_EQ(safeAp.name().error(), api::PortFailure::Unavailable);
}

}  // namespace
