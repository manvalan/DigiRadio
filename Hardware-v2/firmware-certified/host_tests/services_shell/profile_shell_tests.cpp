// uses-cert: stamp-file GOLD 24AF-3FE2-7F69-7ACD
/// @file
/// Tests of the periodic work and of the health part of the profiles.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "boot/health_group_constants.hpp"
#include "fake_key_value_store.hpp"
#include "fake_profile_sink.hpp"
#include "profile_values.hpp"
#include "svc_shell/profile_health_section.hpp"
#include "svc_shell/profile_ticker.hpp"
#include "../section_text.hpp"

namespace {

using namespace svc_test;
using svc::AudioSource;
using svc::ProfiledSource;
using svc::StoreError;

/// Ticker and health over a book and an applier with fakes.
// uses-cert: stamp GOLD 925D-E68F-F2F0-5EF9
class ProfileShellFixture : public ::testing::Test {
protected:
    station_test::FakeKeyValueStore store_;
    svc::ProfileBook book_{store_};
    FakeProfileSink sink_;
    svc::ProfileApplier applier_{book_, sink_};
    svc_shell::ProfileTicker ticker_{book_};
    svc_shell::ProfileHealthSection health_{book_, applier_};

    /// The value of the part.
    // uses-cert: stamp GOLD 8696-C717-6A7B-3D96
    std::string value() const
    {
        return boot_test::textOf(health_.renderValue()).value();
    }

    /// The value with those three words.
    // uses-cert: stamp GOLD BD65-010B-C6CD-7229
    static std::string words(const std::string& load,
                             const std::string& write,
                             const std::string& apply)
    {
        return R"({"load":")" + load + R"(","write":")" + write +
               R"(","apply":")" + apply + R"("})";
    }
};

// uses-cert: stamp GOLD B5DE-57CA-27B8-E212
TEST_F(ProfileShellFixture, TheTickWritesTheDueChange)
{
    core::IPeriodic& work = ticker_;
    ASSERT_TRUE(book_.load().has_value());
    ASSERT_TRUE(book_.put(ProfiledSource::Dab, shapedProfile(), at(kStart)));

    work.tick(at(kJustBeforeWrite));
    EXPECT_EQ(store_.state().writes, 0U);
    work.tick(at(kWriteDue));
    EXPECT_EQ(store_.state().writes, 1U);
}

// uses-cert: stamp GOLD 73E3-F6C9-4CBD-C00D
TEST_F(ProfileShellFixture, IsThePartNamedProfiles)
{
    EXPECT_EQ(health_.name().text(), "profiles");
    EXPECT_EQ(value(), words("not_loaded", "none", "none"));
}

// uses-cert: stamp GOLD 5485-2FAB-1D2C-B994
TEST_F(ProfileShellFixture, SaysWhatTheLoadFound)
{
    const std::pair<StoreError, std::string> failures[]{
        {StoreError::ReadFailed, "read_failed"},
        {StoreError::TooLarge, "corrupt"}};
    for (const auto& [error, word] : failures) {
        store_.state().readFailure = error;
        EXPECT_FALSE(book_.load().has_value());
        EXPECT_EQ(value(), words(word, "none", "none"));
    }
    store_.state().readFailure.reset();
    ASSERT_TRUE(book_.load().has_value());
    EXPECT_EQ(value(), words("empty", "none", "none"));
    store_.state().values[svc::StoreKey::AudioProfiles] = {kUnknownVersion};
    EXPECT_FALSE(book_.load().has_value());
    EXPECT_EQ(value(), words("unknown_version", "none", "none"));
}

// uses-cert: stamp GOLD C73D-9576-9448-7BFD
TEST_F(ProfileShellFixture, SaysHowTheWriteAndTheApplyWent)
{
    ASSERT_TRUE(book_.load().has_value());
    ASSERT_TRUE(book_.put(ProfiledSource::Fm, shapedProfile(), at(kStart)));
    store_.state().writeFailure = StoreError::WriteFailed;
    ticker_.tick(at(kWriteDue));
    sink_.failOnce = svc::SinkError::Failed;
    EXPECT_FALSE(applier_.apply(AudioSource::Fm).has_value());
    EXPECT_EQ(value(), words("empty", "failed", "failed"));

    store_.state().writeFailure.reset();
    ticker_.tick(at(kRetryDue));
    EXPECT_TRUE(applier_.apply(AudioSource::Fm).has_value());
    EXPECT_EQ(value(), words("empty", "written", "applied"));
    ASSERT_TRUE(book_.load().has_value());
    EXPECT_EQ(value(), words("loaded", "written", "applied"));
}

// uses-cert: stamp GOLD 4459-0ED8-66DF-B04F
TEST_F(ProfileShellFixture, TheLongestValueFitsItsShare)
{
    ASSERT_TRUE(book_.load().has_value());
    ASSERT_TRUE(book_.put(ProfiledSource::Fm, shapedProfile(), at(kStart)));
    ticker_.tick(at(kWriteDue));
    EXPECT_TRUE(applier_.apply(AudioSource::Fm).has_value());
    store_.state().values[svc::StoreKey::AudioProfiles] = {kUnknownVersion};
    EXPECT_FALSE(book_.load().has_value());

    EXPECT_EQ(value(), words("unknown_version", "written", "applied"));
    EXPECT_LE(health_.name().text().size() + kMemberPunctuationBytes +
                  value().size(),
              boot::kProfilesPartBytes);
}

}  // namespace
