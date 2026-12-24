// uses-cert: stamp-file GOLD F830-C223-EE3F-21E0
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
// uses-cert: stamp GOLD 06CD-35A4-0CFA-F308
class IdfLinkedNetworkTest : public ::testing::Test {
protected:
    /// Whether the adapter says the link carries this network name.
    // uses-cert: stamp GOLD 4F98-714A-DA1D-8745
    [[nodiscard]] bool carries(const std::string& ssid) const
    {
        return network_.carries(*boot::WifiCredentials::create(
            ssid, boot_shell_test::kTestPassphrase));
    }

    boot_shell_test::FakeEspApRecordApi api_;
    boot_shell::IdfLinkedNetwork network_{api_};
};

}  // namespace

// uses-cert: stamp GOLD EBCD-2E79-3464-FECA
TEST_F(IdfLinkedNetworkTest, TheAssociatedNameIsCarried)
{
    api_.associate(boot_shell_test::kTestSsid);

    EXPECT_TRUE(carries(boot_shell_test::kTestSsid));
}

// uses-cert: stamp GOLD DF9F-0474-20EB-5359
TEST_F(IdfLinkedNetworkTest, AnotherNameIsNotCarried)
{
    api_.associate(boot_shell_test::kTestSsid);

    EXPECT_FALSE(carries(boot_shell_test::kNewerTestSsid));
}

/// Neither the start of the associated name nor a longer one matches.
// uses-cert: stamp GOLD F5BE-4114-7E5D-D3F4
TEST_F(IdfLinkedNetworkTest, AStartOrAnExtensionOfTheNameIsNotCarried)
{
    const std::string name = boot_shell_test::kTestSsid;
    api_.associate(name);

    EXPECT_FALSE(carries(name.substr(0, name.size() - 1)));
    EXPECT_FALSE(carries(name + name));
}

// uses-cert: stamp GOLD 3B9F-839B-ED69-F96A
TEST_F(IdfLinkedNetworkTest, WithNoAssociationNothingIsCarried)
{
    EXPECT_FALSE(carries(boot_shell_test::kTestSsid));
}

// uses-cert: stamp GOLD 2898-CF87-1E41-B6EB
TEST_F(IdfLinkedNetworkTest, AThirtyTwoByteNameIsReadWhole)
{
    const std::string longest(boot::kWifiSsidMaxBytes, 'a');
    api_.associate(longest);

    EXPECT_TRUE(carries(longest));
    EXPECT_FALSE(carries(longest.substr(0, longest.size() - 1)));
}
