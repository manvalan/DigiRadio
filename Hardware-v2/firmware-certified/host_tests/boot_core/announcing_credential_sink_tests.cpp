// uses-cert: stamp-file GOLD 369F-3460-6E84-96AF
/// @file
/// Host tests of the sink that announces newly saved credentials, and of the
/// revision cell it advances.

#include <expected>

#include <gtest/gtest.h>

#include "boot/announcing_credential_sink.hpp"

namespace {

/// Sink that answers what the test sets.
// uses-cert: stamp GOLD 1D9F-C61F-3406-ECB2
class ScriptedSink final : public boot::IWifiCredentialSink {
public:
    /// The scripted outcome.
    // uses-cert: stamp GOLD 762A-7CB3-28B9-7E9C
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
// uses-cert: stamp GOLD C2D4-1EB9-9AA4-9AF5
boot::WifiCredentials credentials()
{
    return boot::WifiCredentials::create("new-ssid", "fake-pass-for-tests")
        .value();
}

}  // namespace

// uses-cert: stamp GOLD C6FB-B4A2-175A-46B6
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

// uses-cert: stamp GOLD C46C-5355-26E8-A249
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
