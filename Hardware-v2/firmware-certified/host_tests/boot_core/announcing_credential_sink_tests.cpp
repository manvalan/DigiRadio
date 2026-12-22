// uses-cert: stamp-file GOLD 3948-1896-F4B6-CC9D
/// @file
/// Host tests of the sink that announces newly saved credentials, and of the
/// revision cell it advances.

#include <expected>

#include <gtest/gtest.h>

#include "boot/announcing_credential_sink.hpp"

namespace {

/// Sink that answers what the test sets.
// uses-cert: stamp GOLD C4BE-2C1C-B4D0-1E3D
class ScriptedSink final : public boot::IWifiCredentialSink {
public:
    /// The scripted outcome.
    // uses-cert: stamp GOLD 5AF4-ED37-4CE2-A712
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override
    {
        savedSsid = credentials.ssid();
        return outcome;
    }

    /// Outcome of every save.
    std::expected<void, boot::CredError> outcome{};
    /// Network name of the last save.
    std::string savedSsid;
};

/// Valid credentials.
// uses-cert: stamp GOLD 31E0-90C6-F78F-14C5
boot::WifiCredentials credentials()
{
    return boot::WifiCredentials::create("new-ssid", "fake-pass-for-tests")
        .value();
}

}  // namespace

// uses-cert: stamp GOLD F1E3-07B6-ED49-3E54
TEST(AnnouncingCredentialSink, ASaveThatWorksAdvancesTheRevision)
{
    ScriptedSink inner;
    boot::CredentialRevisionCell revisions;
    boot::AnnouncingCredentialSink sink(inner, revisions);
    const auto before = revisions.current();

    ASSERT_TRUE(sink.save(credentials()));

    EXPECT_EQ(inner.savedSsid, "new-ssid");
    EXPECT_NE(revisions.current(), before);
}

// uses-cert: stamp GOLD E1A8-044E-CEB8-9648
TEST(AnnouncingCredentialSink, AFailedSaveAnnouncesNothing)
{
    ScriptedSink inner;
    inner.outcome = std::unexpected(boot::CredError::StoreUnavailable);
    boot::CredentialRevisionCell revisions;
    boot::AnnouncingCredentialSink sink(inner, revisions);
    const auto before = revisions.current();

    const auto saved = sink.save(credentials());

    ASSERT_FALSE(saved);
    EXPECT_EQ(saved.error(), boot::CredError::StoreUnavailable);
    EXPECT_EQ(revisions.current(), before);
}
