// uses-cert: stamp-file GOLD 6FBC-E890-6D15-D8F7
/// @file
/// Host tests of the active sound state and of its delayed writing.

#include <cstddef>
#include <thread>

#include <gtest/gtest.h>

#include "dsp/active_sound_record.hpp"
#include "dsp_core/record_test_preset.hpp"
#include "dsp_core/record_test_scene.hpp"
#include "dsp_core/record_test_support.hpp"
#include "dsp_ports/active_sound_store.hpp"
#include "instant_at.hpp"
#include "services/hooked_store.hpp"
#include "sound_store_test_constants.hpp"

namespace {

using namespace sound_store_test;
using dsp::ActiveSoundRecord;
using dsp::ActiveSoundState;
using dsp_ports::ActiveSoundError;
using dsp_ports::ActiveWrite;
using dsp_ports::StoredCondition;
using svc::StoreError;
using svc::StoreKey;
using test_time::at;

/// A state that differs from the factory one.
constexpr ActiveSoundState kRock{dsp::mixer::FactoryScene::Bluetooth,
                                 dsp::FactoryPreset::Rock,
                                 dsp::mixer::OutputPower::On};

/// Another one.
constexpr ActiveSoundState kJazz{dsp::mixer::FactoryScene::WebRadio,
                                 dsp::FactoryPreset::Jazz,
                                 dsp::mixer::OutputPower::Off};

/// A state with the listener's own strips and curve, the strips so muted.
// uses-cert: stamp GOLD 566C-9C2E-F88F-B404
ActiveSoundState customState(dsp::MuteState mute)
{
    return {dsp::CustomScene::of(record_test::testScene(mute)),
            record_test::testPreset().curve, dsp::mixer::OutputPower::Off};
}

/// The store of the active state over a hooked fake.
// uses-cert: stamp GOLD ADD6-1C3D-5039-501F
class ActiveSoundStoreTest : public ::testing::Test {
protected:
    /// The fake underneath.
    // uses-cert: stamp GOLD 0778-2915-D77F-4AFC
    station_test::FakeStoreState& flash() { return hooked_.inner.state(); }

    /// Puts the bytes under the key of the active state.
    // uses-cert: stamp GOLD 919A-7750-0B01-3CC1
    void keep(const record_test::Bytes& bytes)
    {
        flash().values[StoreKey::ActiveSound] = bytes;
    }

    /// What is stored now.
    // uses-cert: stamp GOLD FDAA-BD13-1E57-A7FC
    ActiveSoundState stored()
    {
        return ActiveSoundRecord::decode(
                   flash().values[StoreKey::ActiveSound])
            .value();
    }

    /// Takes the state at that instant.
    // uses-cert: stamp GOLD 005D-0FA6-2196-05F5
    void choose(const ActiveSoundState& state, core::Delay<core::ms> when)
    {
        ASSERT_TRUE(store_.take(state, at(when)).has_value());
    }

    svc_test::HookedStore hooked_;
    dsp_ports::ActiveSoundStore store_{hooked_};
};

}  // namespace

// uses-cert: stamp GOLD BBC1-FAE8-BDFE-11F1
TEST_F(ActiveSoundStoreTest, BeforeTheLoadNothingIsTaken)
{
    EXPECT_EQ(store_.status().load, StoredCondition::Unread);

    EXPECT_EQ(store_.take(kRock, at(kStart)).error(),
              ActiveSoundError::ReadOnly);
    EXPECT_EQ(store_.state(), dsp::kFactoryActiveSound);
}

// uses-cert: stamp GOLD 82F0-4AD1-6834-5BF1
TEST_F(ActiveSoundStoreTest, AMissingRecordGivesTheFactoryState)
{
    store_.load();

    EXPECT_EQ(store_.status().load, StoredCondition::Empty);
    EXPECT_EQ(store_.status().write, ActiveWrite::None);
    EXPECT_EQ(store_.state(), dsp::kFactoryActiveSound);
    EXPECT_EQ(flash().writes, 0U);
}

// uses-cert: stamp GOLD 3434-97F4-9C05-B558
TEST_F(ActiveSoundStoreTest, TheStoredStateComesBack)
{
    keep(ActiveSoundRecord::encode(kRock));

    store_.load();

    EXPECT_EQ(store_.status().load, StoredCondition::Saved);
    EXPECT_EQ(store_.state(), kRock);
}

// uses-cert: stamp GOLD 901B-7F4C-A318-0428
TEST_F(ActiveSoundStoreTest, ACorruptRecordGivesTheFactoryState)
{
    keep(record_test::truncated(ActiveSoundRecord::encode(kRock)));

    store_.load();

    EXPECT_EQ(store_.status().load, StoredCondition::Corrupt);
    EXPECT_EQ(store_.state(), dsp::kFactoryActiveSound);
    choose(kJazz, kStart);
    store_.tick(at(kLater));
    EXPECT_EQ(stored(), kJazz);
}

/// A corrupt record does not stay in flash because what is chosen is what
/// its load gave: the factory state replaces it.
// uses-cert: stamp GOLD CC0E-80EA-1F7F-D1C4
TEST_F(ActiveSoundStoreTest, ChoosingTheFactoryStateReplacesACorruptRecord)
{
    keep(record_test::truncated(ActiveSoundRecord::encode(kRock)));
    store_.load();
    choose(dsp::kFactoryActiveSound, kStart);

    store_.tick(at(kLater));
    choose(dsp::kFactoryActiveSound, kLater);
    store_.tick(at(kMuchLater));

    EXPECT_EQ(flash().writes, 1U);
    EXPECT_EQ(stored(), dsp::kFactoryActiveSound);
}

/// Going back to the factory state before the write still writes it.
// uses-cert: stamp GOLD BFBC-83AB-FB35-C38C
TEST_F(ActiveSoundStoreTest, AReturnToFactoryReplacesACorruptRecord)
{
    keep(record_test::truncated(ActiveSoundRecord::encode(kRock)));
    store_.load();
    choose(kRock, kStart);
    choose(dsp::kFactoryActiveSound, kSecondChange);

    store_.tick(at(kLater));

    EXPECT_EQ(flash().writes, 1U);
    EXPECT_EQ(stored(), dsp::kFactoryActiveSound);
}

/// Choosing it again does not put the write off.
// uses-cert: stamp GOLD 705F-3B0C-CAE3-BC99
TEST_F(ActiveSoundStoreTest, RepeatingTheChoiceOverACorruptRecordKeepsItsTime)
{
    keep(record_test::truncated(ActiveSoundRecord::encode(kRock)));
    store_.load();
    choose(dsp::kFactoryActiveSound, kSecondChange);
    choose(dsp::kFactoryActiveSound, kJustBeforeWrite);

    store_.tick(at(kWriteDue));

    EXPECT_EQ(flash().writes, 1U);
}

// uses-cert: stamp GOLD C3E3-18EC-FE2F-46D2
TEST_F(ActiveSoundStoreTest, ANewerRecordIsNeverWrittenOver)
{
    keep(record_test::resealed(ActiveSoundRecord::encode(kRock),
                               dsp::kRecordVersionOffset,
                               record_test::kNewerActiveVersion));
    store_.load();

    EXPECT_EQ(store_.take(kJazz, at(kStart)).error(),
              ActiveSoundError::ReadOnly);
    store_.tick(at(kLater));

    EXPECT_EQ(store_.status().load, StoredCondition::NewerVersion);
    EXPECT_EQ(store_.state(), dsp::kFactoryActiveSound);
    EXPECT_EQ(flash().writes, 0U);
}

// uses-cert: stamp GOLD 3671-18F9-6883-E894
TEST_F(ActiveSoundStoreTest, SeveralChangesAreOneWriteAfterTheQuietTime)
{
    store_.load();
    choose(kRock, kStart);
    choose(kJazz, kSecondChange);

    store_.tick(at(kJustBeforeWrite));
    EXPECT_EQ(flash().writes, 0U);
    store_.tick(at(kWriteDue));
    store_.tick(at(kLater));

    EXPECT_EQ(flash().writes, 1U);
    EXPECT_EQ(stored(), kJazz);
    EXPECT_EQ(store_.status().write, ActiveWrite::Written);
}

// uses-cert: stamp GOLD 2D3D-F6EB-7132-40B9
TEST_F(ActiveSoundStoreTest, TheSameStateDoesNotStartTheQuietTimeAgain)
{
    store_.load();
    choose(kRock, kSecondChange);
    choose(kRock, kJustBeforeWrite);

    store_.tick(at(kWriteDue));

    EXPECT_EQ(flash().writes, 1U);
}

// uses-cert: stamp GOLD 5ED6-F7B4-053B-CADD
TEST_F(ActiveSoundStoreTest, GoingBackToTheStoredStateWritesNothing)
{
    store_.load();
    choose(kRock, kStart);
    choose(dsp::kFactoryActiveSound, kSecondChange);

    store_.tick(at(kLater));

    EXPECT_EQ(flash().writes, 0U);
}

// uses-cert: stamp GOLD E684-DC03-2685-CE7C
TEST_F(ActiveSoundStoreTest, AFailedWriteIsReportedAndTriedAgainLater)
{
    store_.load();
    choose(kRock, kSecondChange);
    flash().writeFailure = StoreError::WriteFailed;
    store_.tick(at(kWriteDue));
    EXPECT_EQ(store_.status().write, ActiveWrite::Failed);
    flash().writeFailure.reset();

    store_.tick(at(kJustBeforeRetry));
    EXPECT_EQ(flash().writes, 1U);
    store_.tick(at(kRetryDue));

    EXPECT_EQ(flash().writes, 2U);
    EXPECT_EQ(stored(), kRock);
    EXPECT_EQ(store_.status().write, ActiveWrite::Written);
}

// uses-cert: stamp GOLD C670-D07E-73B6-B0A1
TEST_F(ActiveSoundStoreTest, AChangeDuringTheWriteIsWrittenToo)
{
    store_.load();
    choose(kRock, kStart);
    hooked_.during = [this] { choose(kJazz, kWriteDue); };
    store_.tick(at(kWriteDue));
    hooked_.during = nullptr;

    store_.tick(at(kLater));

    EXPECT_EQ(stored(), kJazz);
}

// uses-cert: stamp GOLD 9EAC-1ACC-3E56-7276
TEST_F(ActiveSoundStoreTest, AFailedReadIsTriedAgainAfterTheDelay)
{
    keep(ActiveSoundRecord::encode(kRock));
    flash().readFailure = StoreError::ReadFailed;
    store_.load();
    EXPECT_EQ(store_.status().load, StoredCondition::ReadFailed);
    EXPECT_EQ(store_.take(kJazz, at(kStart)).error(),
              ActiveSoundError::ReadOnly);
    flash().readFailure.reset();

    store_.tick(at(kTooSoonToReload));
    EXPECT_EQ(flash().reads, 1U);
    store_.tick(at(kReloadDue));

    EXPECT_EQ(store_.state(), kRock);
}

// uses-cert: stamp GOLD 9FEC-5536-9F87-4E31
TEST_F(ActiveSoundStoreTest, AChangeAReaderAndTheTickMayMeet)
{
    store_.load();
    std::thread ticker([this] {
        for (std::size_t round = 0; round < kRounds; ++round) {
            store_.tick(at(kLater));
        }
    });
    std::thread reader([this] {
        for (std::size_t round = 0; round < kRounds; ++round) {
            static_cast<void>(store_.state());
            static_cast<void>(store_.status());
        }
    });
    for (std::size_t round = 0; round < kRounds; ++round) {
        static_cast<void>(store_.take(round % 2 ? kRock : kJazz, at(kStart)));
    }
    ticker.join();
    reader.join();
    store_.tick(at(kLater));

    EXPECT_EQ(stored(), store_.state());
}

/// The listener's own strips and curve are written like the names, once
/// they stop moving.
// uses-cert: stamp GOLD 8A2B-8153-1EDB-C40E
TEST_F(ActiveSoundStoreTest, ACustomStateIsWrittenWholeAfterTheQuietTime)
{
    store_.load();
    choose(kRock, kStart);
    choose(customState(dsp::MuteState::Passing), kSecondChange);

    store_.tick(at(kWriteDue));

    EXPECT_EQ(flash().writes, 1U);
    EXPECT_EQ(stored(), customState(dsp::MuteState::Passing));
}

/// Mutes are never kept, so muting a custom scene is no change.
// uses-cert: stamp GOLD AD9A-F6BF-6620-B075
TEST_F(ActiveSoundStoreTest, MutingACustomSceneWritesNothing)
{
    keep(ActiveSoundRecord::encode(customState(dsp::MuteState::Passing)));
    store_.load();
    choose(customState(dsp::MuteState::Muted), kStart);

    store_.tick(at(kLater));

    EXPECT_EQ(flash().writes, 0U);
}

/// An older record is read and left as it is until something changes.
// uses-cert: stamp GOLD 0B07-CD53-F405-7F74
TEST_F(ActiveSoundStoreTest, AnOlderRecordIsNotRewrittenByTheLoad)
{
    keep(record_test::resealed(ActiveSoundRecord::encode(kRock),
                               dsp::kRecordVersionOffset,
                               record_test::kOldActiveVersion));
    store_.load();
    store_.tick(at(kLater));

    EXPECT_EQ(store_.state(), kRock);
    EXPECT_EQ(flash().writes, 0U);
    choose(kJazz, kStart);
    store_.tick(at(kLater));
    EXPECT_EQ(stored(), kJazz);
}
