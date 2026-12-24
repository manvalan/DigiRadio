// uses-cert: stamp-file GOLD 9A49-2E85-EE91-3C18
/// @file
/// Tests of the profiles in RAM and of their delayed writing.
#include <gtest/gtest.h>

#include <cstdint>
#include <thread>
#include <vector>

#include "hooked_store.hpp"
#include "profile_test_constants.hpp"
#include "profile_values.hpp"
#include "svc/profile_book.hpp"
#include "svc/profile_codec.hpp"
#include "svc/profile_constants.hpp"

namespace {

using namespace svc_test;
using svc::ProfileBook;
using svc::ProfileBookError;
using svc::ProfiledSource;
using svc::ProfileLoad;
using svc::ProfileLoadError;
using svc::ProfileWrite;
using svc::StoreError;
using svc::StoreKey;

const auto kPlain = core::SoundProfile::factory();

/// A book over a hooked store.
// uses-cert: stamp GOLD 74BE-84C5-2FF2-BB2C
class ProfileBookFixture : public ::testing::Test {
protected:
    HookedStore store_;
    ProfileBook book_{store_};

    /// The fake underneath.
    // uses-cert: stamp GOLD 204E-F3AD-46A6-9290
    station_test::FakeStoreState& stored() { return store_.inner.state(); }

    /// Puts the bytes under the key of the profiles.
    // uses-cert: stamp GOLD 0F36-02FD-D3CC-1B92
    void keep(const std::vector<std::uint8_t>& bytes)
    {
        stored().values[StoreKey::AudioProfiles] = bytes;
    }

    /// Changes the DAB profile.
    // uses-cert: stamp GOLD 1448-7366-E1FB-D994
    void shapeDab(core::Delay<core::ms> when)
    {
        ASSERT_TRUE(
            book_.put(ProfiledSource::Dab, shapedProfile(), at(when)));
    }
};

// uses-cert: stamp GOLD D52E-EAE4-4A41-AC49
TEST_F(ProfileBookFixture, RefusesChangesBeforeTheLoad)
{
    EXPECT_FALSE(book_.writable());
    EXPECT_EQ(book_.status().load, ProfileLoad::NotLoaded);
    EXPECT_EQ(book_.put(ProfiledSource::Dab, shapedProfile(), at(kStart)),
              std::unexpected(ProfileBookError::ReadOnly));
    EXPECT_EQ(book_.profileOf(ProfiledSource::Dab), kPlain);
}

// uses-cert: stamp GOLD 5F4B-4C2C-F4BA-B65F
TEST_F(ProfileBookFixture, AnAbsentKeyGivesTheFactoryProfiles)
{
    EXPECT_TRUE(book_.load().has_value());

    EXPECT_EQ(book_.status().load, ProfileLoad::Empty);
    EXPECT_EQ(book_.status().write, ProfileWrite::None);
    EXPECT_TRUE(book_.writable());
    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
    EXPECT_EQ(stored().writes, 0U);
}

// uses-cert: stamp GOLD D5C7-B616-386F-E2F8
TEST_F(ProfileBookFixture, TakesTheStoredProfiles)
{
    keep(svc::ProfileCodec::encode(svc::ProfileSet::factory().with(
        ProfiledSource::Dab, shapedProfile())));

    EXPECT_TRUE(book_.load().has_value());
    EXPECT_EQ(book_.status().load, ProfileLoad::Loaded);
    EXPECT_EQ(book_.profileOf(ProfiledSource::Dab), shapedProfile());
    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
}

// uses-cert: stamp GOLD F5CD-104C-41A5-0585
TEST_F(ProfileBookFixture, ACorruptBlobIsReplacedByTheNextChange)
{
    keep({svc::kProfileBlobVersion});

    EXPECT_EQ(book_.load(), std::unexpected(ProfileLoadError::Corrupt));
    EXPECT_EQ(book_.status().load, ProfileLoad::Corrupt);
    EXPECT_TRUE(book_.writable());
    shapeDab(kStart);
    book_.tick(at(kWriteDue));
    EXPECT_EQ(stored().writes, 1U);
}

// uses-cert: stamp GOLD F41B-A566-4800-4DCD
TEST_F(ProfileBookFixture, AValueTooLongIsCorrupt)
{
    stored().readFailure = StoreError::TooLarge;

    EXPECT_EQ(book_.load(), std::unexpected(ProfileLoadError::Corrupt));
    EXPECT_TRUE(book_.writable());
}

// uses-cert: stamp GOLD 9F9C-781C-0F64-DCD4
TEST_F(ProfileBookFixture, ANewerVersionIsNeverWrittenOver)
{
    keep({kUnknownVersion});

    EXPECT_EQ(book_.load(),
              std::unexpected(ProfileLoadError::UnknownVersion));
    EXPECT_EQ(book_.status().load, ProfileLoad::UnknownVersion);
    EXPECT_FALSE(book_.writable());
    EXPECT_EQ(book_.put(ProfiledSource::Dab, shapedProfile(), at(kStart)),
              std::unexpected(ProfileBookError::ReadOnly));
    book_.tick(at(kWriteDue));
    EXPECT_EQ(stored().writes, 0U);
    EXPECT_EQ(stored().reads, 1U);
}

// uses-cert: stamp GOLD C3C8-424A-5302-F430
TEST_F(ProfileBookFixture, AFailedReadIsTriedAgainOncePerDelay)
{
    stored().readFailure = StoreError::ReadFailed;
    EXPECT_EQ(book_.load(), std::unexpected(ProfileLoadError::ReadFailed));
    EXPECT_FALSE(book_.writable());

    book_.tick(at(kFirstReload));
    book_.tick(at(kTooSoonToReload));
    EXPECT_EQ(stored().reads, 2U);
    stored().readFailure.reset();
    book_.tick(at(kSecondReload));
    EXPECT_EQ(book_.status().load, ProfileLoad::Empty);
    EXPECT_TRUE(book_.writable());
    EXPECT_EQ(stored().writes, 0U);
}

// uses-cert: stamp GOLD 5386-3C61-A481-51D8
TEST_F(ProfileBookFixture, WritesOnlyAfterTheQuietTime)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kStart);

    book_.tick(at(kJustBeforeWrite));
    EXPECT_EQ(stored().writes, 0U);
    book_.tick(at(kWriteDue));
    book_.tick(at(kRetryDue));
    EXPECT_EQ(stored().writes, 1U);
    EXPECT_EQ(book_.status().write, ProfileWrite::Written);
    ProfileBook again{store_};
    ASSERT_TRUE(again.load().has_value());
    EXPECT_EQ(again.profileOf(ProfiledSource::Dab), shapedProfile());
}

// uses-cert: stamp GOLD E1C3-A3F6-16EF-87E1
TEST_F(ProfileBookFixture, AChangeUndoneInTimeWritesNothing)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kStart);
    ASSERT_TRUE(book_.put(ProfiledSource::Dab, kPlain, at(kMidway)));

    book_.tick(at(kRetryDue));

    EXPECT_EQ(stored().writes, 0U);
}

// uses-cert: stamp GOLD EDD9-AD31-86CF-3F9D
TEST_F(ProfileBookFixture, AFailedWriteIsReportedAndTriedAgain)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kStart);
    stored().writeFailure = StoreError::WriteFailed;

    book_.tick(at(kWriteDue));
    EXPECT_EQ(book_.status().write, ProfileWrite::Failed);
    stored().writeFailure.reset();
    book_.tick(at(kWriteDue + kJustBeforeWrite));
    EXPECT_EQ(stored().writes, 1U);
    book_.tick(at(kRetryDue));
    EXPECT_EQ(stored().writes, 2U);
    EXPECT_EQ(book_.status().write, ProfileWrite::Written);
}

// uses-cert: stamp GOLD 1822-25AD-CA29-47C2
TEST_F(ProfileBookFixture, AChangeMadeWhileWritingIsWrittenToo)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kStart);
    store_.during = [this] {
        store_.during = nullptr;
        ASSERT_TRUE(book_.put(ProfiledSource::Fm, shapedProfile(),
                              at(kWriteDue)));
    };

    book_.tick(at(kWriteDue));
    book_.tick(at(kRetryDue));

    EXPECT_EQ(stored().writes, 2U);
}

// uses-cert: stamp GOLD BDD8-C47A-B999-4559
TEST_F(ProfileBookFixture, CountsTimeBeyondThirtyTwoBits)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kPast32Bits);

    book_.tick(at(kPast32Bits + kJustBeforeWrite));
    EXPECT_EQ(stored().writes, 0U);
    book_.tick(at(kPast32Bits + kWriteDue));
    EXPECT_EQ(stored().writes, 1U);
}

// uses-cert: stamp GOLD ABF3-B1E6-E928-DCE8
TEST_F(ProfileBookFixture, ChangesReadsAndWritesMayRunTogether)
{
    ASSERT_TRUE(book_.load().has_value());
    std::thread changes([this] {
        for (int i = 0; i < kConcurrentRounds; ++i) {
            const auto next = i % 2 == 0 ? shapedProfile() : kPlain;
            EXPECT_TRUE(book_.put(ProfiledSource::Fm, next, at(kStart)));
        }
    });
    std::thread reads([this] {
        for (int i = 0; i < kConcurrentRounds; ++i) {
            static_cast<void>(book_.profileOf(ProfiledSource::Fm));
            static_cast<void>(book_.status());
        }
    });
    for (int i = 0; i < kConcurrentRounds; ++i) {
        book_.tick(at(kWriteDue));
    }
    changes.join();
    reads.join();

    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
}

}  // namespace
