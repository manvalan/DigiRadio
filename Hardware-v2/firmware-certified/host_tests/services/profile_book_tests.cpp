// uses-cert: stamp-file GOLD B8C4-E8C8-5FE5-1B93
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
// uses-cert: stamp GOLD 051A-704D-10A7-BECE
class ProfileBookFixture : public ::testing::Test {
protected:
    HookedStore store_;
    ProfileBook book_{store_};

    /// The fake underneath.
    // uses-cert: stamp GOLD 6828-F475-D10D-E2C4
    station_test::FakeStoreState& stored() { return store_.inner.state(); }

    /// Puts the bytes under the key of the profiles.
    // uses-cert: stamp GOLD 2E65-CF08-93AD-D606
    void keep(const std::vector<std::uint8_t>& bytes)
    {
        stored().values[StoreKey::AudioProfiles] = bytes;
    }

    /// Changes the DAB profile.
    // uses-cert: stamp GOLD FA82-8829-83DE-A436
    void shapeDab(core::Delay<core::ms> when)
    {
        ASSERT_TRUE(
            book_.put(ProfiledSource::Dab, shapedProfile(), at(when)));
    }
};

// uses-cert: stamp GOLD F4AB-99FF-6E86-9CFD
TEST_F(ProfileBookFixture, RefusesChangesBeforeTheLoad)
{
    EXPECT_FALSE(book_.writable());
    EXPECT_EQ(book_.status().load, ProfileLoad::NotLoaded);
    EXPECT_EQ(book_.put(ProfiledSource::Dab, shapedProfile(), at(kStart)),
              std::unexpected(ProfileBookError::ReadOnly));
    EXPECT_EQ(book_.profileOf(ProfiledSource::Dab), kPlain);
}

// uses-cert: stamp GOLD 71A1-944B-C845-0245
TEST_F(ProfileBookFixture, AnAbsentKeyGivesTheFactoryProfiles)
{
    EXPECT_TRUE(book_.load().has_value());

    EXPECT_EQ(book_.status().load, ProfileLoad::Empty);
    EXPECT_EQ(book_.status().write, ProfileWrite::None);
    EXPECT_TRUE(book_.writable());
    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
    EXPECT_EQ(stored().writes, 0U);
}

// uses-cert: stamp GOLD A077-095D-02FA-370F
TEST_F(ProfileBookFixture, TakesTheStoredProfiles)
{
    keep(svc::ProfileCodec::encode(svc::ProfileSet::factory().with(
        ProfiledSource::Dab, shapedProfile())));

    EXPECT_TRUE(book_.load().has_value());
    EXPECT_EQ(book_.status().load, ProfileLoad::Loaded);
    EXPECT_EQ(book_.profileOf(ProfiledSource::Dab), shapedProfile());
    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
}

// uses-cert: stamp GOLD 82F9-7C40-05E7-5D56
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

// uses-cert: stamp GOLD 8E89-C15E-7B75-D3A1
TEST_F(ProfileBookFixture, AValueTooLongIsCorrupt)
{
    stored().readFailure = StoreError::TooLarge;

    EXPECT_EQ(book_.load(), std::unexpected(ProfileLoadError::Corrupt));
    EXPECT_TRUE(book_.writable());
}

// uses-cert: stamp GOLD C231-A94D-094F-E9CB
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

// uses-cert: stamp GOLD 193D-1228-DADA-370C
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

// uses-cert: stamp GOLD 5D56-099D-521B-0938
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

// uses-cert: stamp GOLD A7DF-B3DD-151F-C67E
TEST_F(ProfileBookFixture, AChangeUndoneInTimeWritesNothing)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kStart);
    ASSERT_TRUE(book_.put(ProfiledSource::Dab, kPlain, at(kMidway)));

    book_.tick(at(kRetryDue));

    EXPECT_EQ(stored().writes, 0U);
}

// uses-cert: stamp GOLD DFF2-C733-9051-378C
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

// uses-cert: stamp GOLD 1F2B-B4AA-EAB4-3103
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

// uses-cert: stamp GOLD D2FA-072D-D19E-93C7
TEST_F(ProfileBookFixture, CountsTimeBeyondThirtyTwoBits)
{
    ASSERT_TRUE(book_.load().has_value());
    shapeDab(kPast32Bits);

    book_.tick(at(kPast32Bits + kJustBeforeWrite));
    EXPECT_EQ(stored().writes, 0U);
    book_.tick(at(kPast32Bits + kWriteDue));
    EXPECT_EQ(stored().writes, 1U);
}

// uses-cert: stamp GOLD 69AE-DAF1-5B22-97A2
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
