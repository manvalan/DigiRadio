// uses-cert: stamp-file GOLD 7731-BA4C-25EE-F61E
/// @file
/// Host tests of the join with credentials saved while the board runs.

#include <cstddef>
#include <expected>
#include <string>

#include <gtest/gtest.h>

#include "boot/saved_credentials_join.hpp"
#include "../instant_at.hpp"

namespace {

/// Source that holds what the test stores.
// uses-cert: stamp GOLD 7957-807C-6A32-386E
class StoredSource final : public boot::IWifiCredentialSource {
public:
    /// The stored network, or nothing.
    // uses-cert: stamp GOLD 0977-B0BC-F0D3-9DFB
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        if (ssid.empty()) {
            return std::unexpected(boot::CredError::SsidMissing);
        }
        return boot::WifiCredentials::create(ssid, "fake-pass-for-tests");
    }

    /// Stored network name.
    std::string ssid;
};

/// Station that notes the joins it is asked for.
// uses-cert: stamp GOLD 6CF0-426E-EDBA-0AB3
class NotedWifi final : public boot::IWifi {
public:
    /// Notes the join, which fails while the station is busy.
    // uses-cert: stamp GOLD B2A5-3B55-6A2D-CEA7
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        if (busy) {
            return std::unexpected(boot::BootError::ConnectFailed);
        }
        joined += credentials.ssid();
        return {};
    }

    /// What the test sets.
    // uses-cert: stamp GOLD 7A3F-E4ED-8D60-F2E8
    [[nodiscard]] bool isConnected() const override { return up; }

    /// Never asked here.
    // uses-cert: stamp GOLD C300-15D8-9762-CC05
    [[nodiscard]] std::string ipAddress() const override { return {}; }

    /// Names of the networks joined, one after the other.
    std::string joined;
    /// Whether the link works.
    bool up = false;
    /// Whether the station refuses a join now.
    bool busy = false;
};

/// A board that found no credentials at its start.
// uses-cert: stamp GOLD 9902-27A4-AE5A-360E
class SavedCredentialsJoinTest : public ::testing::Test {
protected:
    /// The boot published that nothing was stored.
    // uses-cert: stamp GOLD A366-64EA-75C4-F5C3
    SavedCredentialsJoinTest()
    {
        presence_.set(boot::CredentialPresence::Missing);
    }

    /// Stores a network and announces it, as wifi-set does.
    // uses-cert: stamp GOLD D22E-F976-55CC-C9F2
    void save(const std::string& ssid)
    {
        source_.ssid = ssid;
        revisions_.advance();
    }

    /// One tick of the Wi-Fi task.
    // uses-cert: stamp GOLD F1B4-911E-557B-4E7C
    void tick() { join_.tick(test_time::at(core::Delay<core::ms>{0})); }

    boot::CredentialRevisionCell revisions_;
    StoredSource source_;
    NotedWifi wifi_;
    boot::CredentialPresenceCell presence_;
    boot::SavedCredentialsJoin join_{revisions_, source_, wifi_, presence_};
};

}  // namespace

// uses-cert: stamp GOLD 07B6-248B-9120-E80B
TEST_F(SavedCredentialsJoinTest, NothingSavedAsksNothing)
{
    tick();
    EXPECT_EQ(wifi_.joined, "");
    EXPECT_EQ(presence_.get(), boot::CredentialPresence::Missing);
}

// uses-cert: stamp GOLD B58B-A36E-2D47-1AC7
TEST_F(SavedCredentialsJoinTest, ASaveIsJoinedOnceWithoutARestart)
{
    save("home");
    tick();
    tick();
    EXPECT_EQ(wifi_.joined, "home");
    EXPECT_EQ(presence_.get(), boot::CredentialPresence::Present);
}

// uses-cert: stamp GOLD 7BC6-A242-A860-9B9A
TEST_F(SavedCredentialsJoinTest, ARefusedJoinIsAskedAgain)
{
    wifi_.busy = true;
    save("home");
    tick();
    EXPECT_EQ(presence_.get(), boot::CredentialPresence::Missing);
    wifi_.busy = false;
    tick();
    EXPECT_EQ(wifi_.joined, "home");
}

// uses-cert: stamp GOLD 0027-7ADB-60C0-A730
TEST_F(SavedCredentialsJoinTest, AWorkingLinkIsLeftAloneUntilItDrops)
{
    wifi_.up = true;
    save("home");
    tick();
    EXPECT_EQ(wifi_.joined, "");
    wifi_.up = false;
    tick();
    EXPECT_EQ(wifi_.joined, "home");
}

// uses-cert: stamp GOLD 8A8E-A182-9455-D222
TEST_F(SavedCredentialsJoinTest, ASecondSaveIsJoinedToo)
{
    save("first");
    tick();
    save("second");
    tick();
    EXPECT_EQ(wifi_.joined, "firstsecond");
}
