// uses-cert: stamp-file GOLD D5A4-EA5F-40F4-5619
/// @file
/// The save of the credentials written on the setup page.

#include <expected>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/wifi_credential_sink.hpp"
#include "fake_update_state.hpp"
#include "setup_ap/wifi_setup_adapter.hpp"
#include "setup_test_constants.hpp"

namespace setup_ap_test {
namespace {

/// Sink that keeps the names it is given and can fail on demand.
// uses-cert: stamp GOLD 1749-1F58-9170-9496
class FakeSink final : public boot::IWifiCredentialSink {
public:
    /// Writes into the list, which must outlive the fake.
    // uses-cert: stamp GOLD 1A31-FCE6-EA15-3F3A
    explicit FakeSink(std::vector<std::string>& saved) : saved_(saved) {}

    /// Makes every later save fail.
    // uses-cert: stamp GOLD 59E3-9AA0-03DC-3CCA
    void fail() { failing_ = true; }

    // uses-cert: stamp GOLD 5578-9CD4-167B-8E45
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override
    {
        if (failing_) {
            return std::unexpected(boot::CredError::StoreUnavailable);
        }
        saved_.emplace_back(credentials.ssid());
        return {};
    }

private:
    std::vector<std::string>& saved_;
    bool failing_ = false;
};

/// The adapter over the two fakes.
// uses-cert: stamp GOLD BA98-570C-CCE2-7741
class WifiSetupAdapterTest : public ::testing::Test {
protected:
    std::vector<std::string> saved_;
    FakeSink sink_{saved_};
    FakeUpdateState update_;
    setup_ap::WifiSetupAdapter adapter_{sink_, update_};
    const boot::WifiCredentials home_ =
        boot::WifiCredentials::create(kSsid, kPassphrase).value();
};

// uses-cert: stamp GOLD 541B-BDFE-0234-E55F
TEST_F(WifiSetupAdapterTest, savesThroughTheSink)
{
    ASSERT_TRUE(adapter_.store(home_).has_value());
    EXPECT_EQ(saved_, std::vector<std::string>{kSsid});
}

// uses-cert: stamp GOLD 9CD1-75CC-0072-24D0
TEST_F(WifiSetupAdapterTest, writesNothingDuringAnUpdate)
{
    update_.begin();
    EXPECT_EQ(adapter_.store(home_).error(), api::PortFailure::Busy);
    EXPECT_TRUE(saved_.empty());
}

// uses-cert: stamp GOLD E106-6F69-0C00-4C3F
TEST_F(WifiSetupAdapterTest, reportsAFailedSave)
{
    sink_.fail();
    EXPECT_EQ(adapter_.store(home_).error(), api::PortFailure::StoreFailed);
}

// uses-cert: stamp GOLD 4E4D-0EFF-7D68-972C
TEST_F(WifiSetupAdapterTest, doesNotOfferToForget)
{
    EXPECT_EQ(adapter_.forget().error(), api::PortFailure::NotAvailable);
    EXPECT_TRUE(saved_.empty());
}

}  // namespace
}  // namespace setup_ap_test
