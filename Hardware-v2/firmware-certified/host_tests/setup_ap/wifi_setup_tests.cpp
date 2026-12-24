// uses-cert: stamp-file GOLD 61A4-1ED0-94FB-87A4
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
// uses-cert: stamp GOLD 22A0-7645-23D0-5B15
class FakeSink final : public boot::IWifiCredentialSink {
public:
    /// Writes into the list, which must outlive the fake.
    // uses-cert: stamp GOLD 2FD3-3D58-EB73-DFC0
    explicit FakeSink(std::vector<std::string>& saved) : saved_(saved) {}

    /// Makes every later save fail.
    // uses-cert: stamp GOLD C4E4-3430-68DE-7DF0
    void fail() { failing_ = true; }

    // uses-cert: stamp GOLD 3AF2-0E6F-7D17-70FC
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
// uses-cert: stamp GOLD 8885-5AD4-0F63-1955
class WifiSetupAdapterTest : public ::testing::Test {
protected:
    std::vector<std::string> saved_;
    FakeSink sink_{saved_};
    FakeUpdateState update_;
    setup_ap::WifiSetupAdapter adapter_{sink_, update_};
    const boot::WifiCredentials home_ =
        boot::WifiCredentials::create(kSsid, kPassphrase).value();
};

// uses-cert: stamp GOLD C810-1A7F-7936-ECE3
TEST_F(WifiSetupAdapterTest, savesThroughTheSink)
{
    ASSERT_TRUE(adapter_.store(home_).has_value());
    EXPECT_EQ(saved_, std::vector<std::string>{kSsid});
}

// uses-cert: stamp GOLD AC30-DAAA-338D-C3AD
TEST_F(WifiSetupAdapterTest, writesNothingDuringAnUpdate)
{
    update_.begin();
    EXPECT_EQ(adapter_.store(home_).error(), api::PortFailure::Busy);
    EXPECT_TRUE(saved_.empty());
}

// uses-cert: stamp GOLD 8D77-7CB2-84FF-F6F7
TEST_F(WifiSetupAdapterTest, reportsAFailedSave)
{
    sink_.fail();
    EXPECT_EQ(adapter_.store(home_).error(), api::PortFailure::StoreFailed);
}

// uses-cert: stamp GOLD 2C56-24DB-4851-7773
TEST_F(WifiSetupAdapterTest, doesNotOfferToForget)
{
    EXPECT_EQ(adapter_.forget().error(), api::PortFailure::NotAvailable);
    EXPECT_TRUE(saved_.empty());
}

}  // namespace
}  // namespace setup_ap_test
