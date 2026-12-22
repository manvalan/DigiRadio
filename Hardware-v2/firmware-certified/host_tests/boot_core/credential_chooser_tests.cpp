// uses-cert: stamp-file GOLD FF99-E750-3737-B229
/// @file
/// Host tests of the choice between the production and the safe credentials:
/// five failures in a row move to the other store (K9).

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "boot/credential_chooser.hpp"
#include "boot/wifi_constants.hpp"

namespace {

using boot::AttemptOutcome;
using boot::CredentialOrigin;
using boot::CredentialsChange;

/// Network names of the two stores.
constexpr char kProdSsid[] = "prod-ssid";
constexpr char kSafeSsid[] = "safe-ssid";

/// Store whose content the test sets.
// uses-cert: stamp GOLD 5AC1-56B6-DA20-E89E
class StoredSource final : public boot::IWifiCredentialSource {
public:
    /// Holds the network of the given name.
    // uses-cert: stamp GOLD 7AA6-3087-4DC4-97E7
    explicit StoredSource(const char* name) : ssid(name) {}

    /// The stored credentials, or that there are none.
    // uses-cert: stamp GOLD 0FDC-71D0-91E5-6D9C
    std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        if (!ssid) {
            return std::unexpected(boot::CredError::SsidMissing);
        }
        return boot::WifiCredentials::create(*ssid, "fake-pass-for-tests");
    }

    /// Network name; empty when nothing is stored.
    std::optional<std::string> ssid;
};

/// Fixture: both stores hold credentials.
// uses-cert: stamp GOLD F42C-9F82-9889-B723
class CredentialChooserFixture : public ::testing::Test {
protected:
    /// Reports the given number of failed attempts.
    // uses-cert: stamp GOLD 8D58-EB33-C9EE-6806
    void fail(std::uint32_t times)
    {
        for (std::uint32_t done = 0; done < times; ++done) {
            chooser_.observe(AttemptOutcome::Failed);
        }
    }

    /// Network name the chooser answers with.
    // uses-cert: stamp GOLD 5BF4-F9B9-FA78-9A98
    std::string ssid() const
    {
        const auto read = chooser_.read();
        return read ? std::string(read->ssid()) : std::string();
    }

    StoredSource production_{kProdSsid};
    StoredSource safe_{kSafeSsid};
    boot::CredentialRevisionCell revisions_;
    boot::CredentialChooser chooser_{production_, safe_, revisions_};
};

/// Failures that are one short of a switch.
constexpr std::uint32_t kAlmost = boot::kCredentialSwitchAfterFailures - 1;

}  // namespace

// uses-cert: stamp GOLD 049B-8DAC-3182-EF47
TEST_F(CredentialChooserFixture, StartsFromTheProductionStore)
{
    EXPECT_EQ(ssid(), kProdSsid);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Production);
}

// uses-cert: stamp GOLD 70C8-AC09-0BC3-E87A
TEST_F(CredentialChooserFixture, FiveFailuresInARowMoveToTheSafeStore)
{
    fail(kAlmost);
    EXPECT_EQ(ssid(), kProdSsid);
    EXPECT_EQ(chooser_.change(), CredentialsChange::Unchanged);

    fail(1);

    EXPECT_EQ(ssid(), kSafeSsid);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Safe);
    EXPECT_EQ(chooser_.change(), CredentialsChange::Changed);
}

// uses-cert: stamp GOLD 8203-2420-57DB-9546
TEST_F(CredentialChooserFixture, FiveMoreFailuresGoBackToProduction)
{
    fail(boot::kCredentialSwitchAfterFailures);
    fail(kAlmost);
    EXPECT_EQ(ssid(), kSafeSsid);

    fail(1);

    EXPECT_EQ(ssid(), kProdSsid);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Production);
}

// uses-cert: stamp GOLD B99E-D50B-1418-F75E
TEST_F(CredentialChooserFixture, AJoinClearsTheCountAndKeepsTheStore)
{
    fail(boot::kCredentialSwitchAfterFailures);
    fail(kAlmost);

    chooser_.observe(AttemptOutcome::Joined);
    fail(kAlmost);

    EXPECT_EQ(ssid(), kSafeSsid);
    EXPECT_EQ(chooser_.change(), CredentialsChange::Unchanged);
}

// uses-cert: stamp GOLD C56C-6951-5540-C4C2
TEST_F(CredentialChooserFixture, WithoutSafeCredentialsItStaysOnProduction)
{
    safe_.ssid.reset();

    fail(boot::kCredentialSwitchAfterFailures);

    EXPECT_EQ(ssid(), kProdSsid);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Production);
    EXPECT_EQ(chooser_.change(), CredentialsChange::Unchanged);
}

// uses-cert: stamp GOLD C736-3BD8-AC49-FBD3
TEST_F(CredentialChooserFixture, WithoutProductionCredentialsItUsesTheSafe)
{
    production_.ssid.reset();

    EXPECT_EQ(ssid(), kSafeSsid);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Safe);
    fail(boot::kCredentialSwitchAfterFailures);
    EXPECT_EQ(ssid(), kSafeSsid);
}

// uses-cert: stamp GOLD CD3E-9C34-6DF5-78A1
TEST_F(CredentialChooserFixture, TheStoreThatJoinedStaysWhenTheOtherAppears)
{
    production_.ssid.reset();
    chooser_.observe(AttemptOutcome::Joined);

    production_.ssid = kProdSsid;

    EXPECT_EQ(ssid(), kSafeSsid);
}

// uses-cert: stamp GOLD 0EF1-7C6D-5A5E-FF82
TEST_F(CredentialChooserFixture, FourFailuresAndAJoinChangeNothing)
{
    fail(kAlmost);
    chooser_.observe(AttemptOutcome::Joined);
    fail(kAlmost);

    EXPECT_EQ(ssid(), kProdSsid);
}

// uses-cert: stamp GOLD A4A3-B1C1-BA41-12AE
TEST_F(CredentialChooserFixture, BothStoresEmptyGiveTheErrorOfTheOther)
{
    production_.ssid.reset();
    safe_.ssid.reset();

    const auto read = chooser_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::SsidMissing);
}

// uses-cert: stamp GOLD 7AA9-04E4-1FF8-5E7F
TEST_F(CredentialChooserFixture, NewCredentialsStartAgainFromProduction)
{
    fail(boot::kCredentialSwitchAfterFailures);
    fail(kAlmost);

    revisions_.advance();
    chooser_.refresh();

    EXPECT_EQ(chooser_.change(), CredentialsChange::Changed);
    EXPECT_EQ(chooser_.origin(), CredentialOrigin::Production);
    fail(kAlmost);
    EXPECT_EQ(ssid(), kProdSsid);
}

// uses-cert: stamp GOLD F978-0E9A-9B6A-D077
TEST_F(CredentialChooserFixture, ARefreshWithNothingNewChangesNothing)
{
    fail(kAlmost);

    chooser_.refresh();

    EXPECT_EQ(chooser_.change(), CredentialsChange::Unchanged);
    fail(1);
    EXPECT_EQ(ssid(), kSafeSsid);
}

// uses-cert: stamp GOLD A109-023B-B527-3E9D
TEST_F(CredentialChooserFixture, ARevisionIsSeenOnce)
{
    revisions_.advance();
    chooser_.refresh();
    chooser_.refresh();

    EXPECT_EQ(chooser_.change(), CredentialsChange::Unchanged);
}
