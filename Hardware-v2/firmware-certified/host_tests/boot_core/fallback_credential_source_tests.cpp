// uses-cert: stamp-file GOLD 6C61-64B8-A637-D053
/// @file
/// Host tests of the credential source that asks the production credentials
/// first and the safe ones when the production has none.

#include <cstddef>
#include <expected>

#include <gtest/gtest.h>

#include "boot/fallback_credential_source.hpp"

namespace {

/// What the sources were asked: reads of each, in an outside log.
// uses-cert: stamp GOLD CE74-8A97-2C21-6048
struct AskLog {
    /// Reads of the primary source.
    std::size_t primary = 0;
    /// Reads of the fallback source.
    std::size_t fallback = 0;
};

/// Source that counts its reads and answers what it was given.
// uses-cert: stamp GOLD 9606-6E42-3885-ECBD
class ScriptedSource final : public boot::IWifiCredentialSource {
public:
    /// Counts its reads in the given counter.
    // uses-cert: stamp GOLD 699E-A189-AA43-EC1A
    ScriptedSource(std::size_t& reads,
                   std::expected<boot::WifiCredentials, boot::CredError> answer)
        : reads_(reads), answer_(std::move(answer))
    {
    }

    /// The scripted answer.
    // uses-cert: stamp GOLD 3B81-F94E-591D-8DAF
    std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        ++reads_;
        return answer_;
    }

private:
    std::size_t& reads_;
    std::expected<boot::WifiCredentials, boot::CredError> answer_;
};

/// Valid credentials with the given network name.
// uses-cert: stamp GOLD 0365-332A-3E47-0FF7
boot::WifiCredentials credentialsOf(const char* ssid)
{
    return boot::WifiCredentials::create(ssid, "fake-pass-for-tests").value();
}

/// A source with no credentials.
// uses-cert: stamp GOLD D0F5-80C7-A7B4-F7DD
std::expected<boot::WifiCredentials, boot::CredError> none(
    boot::CredError error)
{
    return std::unexpected(error);
}

}  // namespace

/// With production credentials, the safe ones are not even read.
// uses-cert: stamp GOLD E001-C776-C747-FD8E
TEST(FallbackCredentialSource, TheFirstSourceWinsWhenItHasCredentials)
{
    AskLog log;
    const ScriptedSource first(log.primary, credentialsOf("prod-ssid"));
    const ScriptedSource second(log.fallback, credentialsOf("safe-ssid"));
    const boot::FallbackCredentialSource source(first, second);

    EXPECT_EQ(source.read()->ssid(), "prod-ssid");
    EXPECT_EQ(log.fallback, 0U);
}

/// Without production credentials, or with a corrupt record, the safe ones
/// are used.
// uses-cert: stamp GOLD 6156-A946-CD06-2484
TEST(FallbackCredentialSource, TheSecondSourceIsUsedWhenTheFirstFails)
{
    for (const auto error : {boot::CredError::SsidMissing,
                             boot::CredError::StoreUnavailable}) {
        AskLog log;
        const ScriptedSource first(log.primary, none(error));
        const ScriptedSource second(log.fallback, credentialsOf("safe-ssid"));
        const boot::FallbackCredentialSource source(first, second);

        EXPECT_EQ(source.read()->ssid(), "safe-ssid");
    }
}

/// When both fail, the error is the one of the safe source, the last resort.
// uses-cert: stamp GOLD CADE-2A44-71EC-FAAC
TEST(FallbackCredentialSource, BothFailingGivesTheLastError)
{
    AskLog log;
    const ScriptedSource first(log.primary,
                               none(boot::CredError::StoreUnavailable));
    const ScriptedSource second(log.fallback,
                                none(boot::CredError::PassphraseMissing));
    const boot::FallbackCredentialSource source(first, second);

    const auto read = source.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::PassphraseMissing);
}
