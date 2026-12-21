// uses-cert: stamp-file GOLD 83C9-F203-506A-F7B0
/// @file
/// Host tests of the credential source that asks the production credentials
/// first and the safe ones when the production has none.

#include <cstddef>
#include <expected>

#include <gtest/gtest.h>

#include "boot/fallback_credential_source.hpp"

namespace {

/// What the sources were asked: reads of each, in an outside log.
// uses-cert: stamp GOLD 5F21-99ED-4DD7-C478
struct AskLog {
    /// Reads of the primary source.
    std::size_t primary = 0;
    /// Reads of the fallback source.
    std::size_t fallback = 0;
};

/// Source that counts its reads and answers what it was given.
// uses-cert: stamp GOLD 8744-0AB6-A3A4-4A49
class ScriptedSource final : public boot::IWifiCredentialSource {
public:
    /// Counts its reads in the given counter.
    // uses-cert: stamp GOLD 531A-E865-E4C0-0264
    ScriptedSource(std::size_t& reads,
                   std::expected<boot::WifiCredentials, boot::CredError> answer)
        : reads_(reads), answer_(std::move(answer))
    {
    }

    /// The scripted answer.
    // uses-cert: stamp GOLD F20B-A5E8-207D-287C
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
// uses-cert: stamp GOLD C0C0-91CB-8605-DC29
boot::WifiCredentials credentialsOf(const char* ssid)
{
    return boot::WifiCredentials::create(ssid, "fake-pass-for-tests").value();
}

/// A source with no credentials.
// uses-cert: stamp GOLD DF02-41AE-3EDA-C911
std::expected<boot::WifiCredentials, boot::CredError> none(
    boot::CredError error)
{
    return std::unexpected(error);
}

}  // namespace

/// With production credentials, the safe ones are not even read.
// uses-cert: stamp GOLD 44FF-4CE3-1F83-DA11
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
// uses-cert: stamp GOLD E34E-AAE2-891D-0279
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
// uses-cert: stamp GOLD 39EC-485C-532A-5CC6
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
