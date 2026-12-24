// uses-cert: stamp-file GOLD ACA5-209E-0095-AFC9
/// @file
/// Tests of the comparison of the associated network with the credentials.
#include <gtest/gtest.h>

#include <string>

#include "boot/wifi_constants.hpp"
#include "boot_shell/idf_linked_network.hpp"
#include "fake_esp_ap_record_api.hpp"
#include "shell_test_constants.hpp"

namespace {

/// The adapter over the fake record.
// uses-cert: stamp GOLD 1984-116A-83E7-5E1B
class IdfLinkedNetworkTest : public ::testing::Test {
protected:
    /// Whether the adapter says the link carries this network name.
    // uses-cert: stamp GOLD 143E-B075-E805-2E0A
    [[nodiscard]] bool carries(const std::string& ssid) const
    {
        return network_.carries(*boot::WifiCredentials::create(
            ssid, boot_shell_test::kTestPassphrase));
    }

    boot_shell_test::FakeEspApRecordApi api_;
    boot_shell::IdfLinkedNetwork network_{api_};
};

}  // namespace

// uses-cert: stamp GOLD 725A-570A-3BCA-4ED4
TEST_F(IdfLinkedNetworkTest, TheAssociatedNameIsCarried)
{
    api_.associate(boot_shell_test::kTestSsid);

    EXPECT_TRUE(carries(boot_shell_test::kTestSsid));
}

// uses-cert: stamp GOLD F253-A4A4-30C1-4423
TEST_F(IdfLinkedNetworkTest, AnotherNameIsNotCarried)
{
    api_.associate(boot_shell_test::kTestSsid);

    EXPECT_FALSE(carries(boot_shell_test::kNewerTestSsid));
}

/// Neither the start of the associated name nor a longer one matches.
// uses-cert: stamp GOLD B5ED-71F5-A1AB-1BD6
TEST_F(IdfLinkedNetworkTest, AStartOrAnExtensionOfTheNameIsNotCarried)
{
    const std::string name = boot_shell_test::kTestSsid;
    api_.associate(name);

    EXPECT_FALSE(carries(name.substr(0, name.size() - 1)));
    EXPECT_FALSE(carries(name + name));
}

// uses-cert: stamp GOLD 6694-CA40-AF74-2787
TEST_F(IdfLinkedNetworkTest, WithNoAssociationNothingIsCarried)
{
    EXPECT_FALSE(carries(boot_shell_test::kTestSsid));
}

// uses-cert: stamp GOLD A5A8-2147-0F1C-DEBC
TEST_F(IdfLinkedNetworkTest, AThirtyTwoByteNameIsReadWhole)
{
    const std::string longest(boot::kWifiSsidMaxBytes, 'a');
    api_.associate(longest);

    EXPECT_TRUE(carries(longest));
    EXPECT_FALSE(carries(longest.substr(0, longest.size() - 1)));
}
