// uses-cert: stamp-file GOLD 4A0D-2E00-C7A4-BD18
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
// uses-cert: stamp GOLD B46B-ECF4-D895-A68A
class StoredSource final : public boot::IWifiCredentialSource {
public:
    /// The stored network, or nothing.
    // uses-cert: stamp GOLD 7D9F-DE52-7DC9-94B7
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
// uses-cert: stamp GOLD EC39-5175-75B1-FE3F
class NotedWifi final : public boot::IWifi {
public:
    /// Notes the join, which fails while the station is busy.
    // uses-cert: stamp GOLD E59D-BAC9-D613-82F1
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
    // uses-cert: stamp GOLD 0C73-7CDC-3ED7-7272
    [[nodiscard]] bool isConnected() const override { return up; }

    /// Never asked here.
    // uses-cert: stamp GOLD 9E3F-3006-6FAB-6EE9
    [[nodiscard]] std::string ipAddress() const override { return {}; }

    /// Names of the networks joined, one after the other.
    std::string joined;
    /// Whether the link works.
    bool up = false;
    /// Whether the station refuses a join now.
    bool busy = false;
};

/// A board that found no credentials at its start.
// uses-cert: stamp GOLD AA90-06E2-492E-B966
class SavedCredentialsJoinTest : public ::testing::Test {
protected:
    /// The boot published that nothing was stored.
    // uses-cert: stamp GOLD 0B88-B755-6C9D-C810
    SavedCredentialsJoinTest()
    {
        presence_.set(boot::CredentialPresence::Missing);
    }

    /// Stores a network and announces it, as wifi-set does.
    // uses-cert: stamp GOLD 68AB-A626-D5AF-5B10
    void save(const std::string& ssid)
    {
        source_.ssid = ssid;
        revisions_.advance();
    }

    /// One tick of the Wi-Fi task.
    // uses-cert: stamp GOLD 0420-F037-D436-F29A
    void tick() { join_.tick(test_time::at(core::Delay<core::ms>{0})); }

    boot::CredentialRevisionCell revisions_;
    StoredSource source_;
    NotedWifi wifi_;
    boot::CredentialPresenceCell presence_;
    boot::SavedCredentialsJoin join_{revisions_, source_, wifi_, presence_};
};

}  // namespace

// uses-cert: stamp GOLD 6C6C-B7D6-708D-E071
TEST_F(SavedCredentialsJoinTest, NothingSavedAsksNothing)
{
    tick();
    EXPECT_EQ(wifi_.joined, "");
    EXPECT_EQ(presence_.get(), boot::CredentialPresence::Missing);
}

// uses-cert: stamp GOLD E635-6A8E-957A-5702
TEST_F(SavedCredentialsJoinTest, ASaveIsJoinedOnceWithoutARestart)
{
    save("home");
    tick();
    tick();
    EXPECT_EQ(wifi_.joined, "home");
    EXPECT_EQ(presence_.get(), boot::CredentialPresence::Present);
}

// uses-cert: stamp GOLD E72C-DE3E-5561-66D2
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

// uses-cert: stamp GOLD 8D22-2A73-B829-DA93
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

// uses-cert: stamp GOLD 9913-BEFC-BF79-9F19
TEST_F(SavedCredentialsJoinTest, ASecondSaveIsJoinedToo)
{
    save("first");
    tick();
    save("second");
    tick();
    EXPECT_EQ(wifi_.joined, "firstsecond");
}
