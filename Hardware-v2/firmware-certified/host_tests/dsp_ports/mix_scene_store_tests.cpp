// uses-cert: stamp-file GOLD EAAE-889B-04F2-56D7
/// @file
/// Host tests of the scenes the user saves.

#include <cstddef>
#include <thread>

#include <gtest/gtest.h>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_record.hpp"
#include "dsp_core/record_test_scene.hpp"
#include "dsp_core/record_test_support.hpp"
#include "dsp_ports/mix_scene_store.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_store_test_constants.hpp"

namespace {

using namespace sound_store_test;
using dsp_ports::SlotError;
using dsp_ports::StoredCondition;
using record_test::testScene;
using svc::StoreError;
using svc::StoreKey;
using Slot = dsp::mixer::UserSceneSlot;

/// The store of the scenes over the fake.
// uses-cert: stamp GOLD 64CE-473A-BCE3-5699
class MixSceneStoreTest : public ::testing::Test {
protected:
    /// What the fake holds under the key of the test slot.
    // uses-cert: stamp GOLD 8D2A-0B1F-FFCE-EB8F
    record_test::Bytes& stored()
    {
        return flash_.state().values[StoreKey::MixScene3];
    }

    /// Expects both changes of the slot to be refused without a write.
    // uses-cert: stamp GOLD 5095-AF22-B1D3-5ACE
    void expectReadOnly(SlotError error)
    {
        EXPECT_EQ(store_.save(slot_, testScene()).error(), error);
        EXPECT_EQ(store_.clear(slot_).error(), error);
        EXPECT_EQ(flash_.state().writes, 0U);
    }

    station_test::FakeKeyValueStore flash_;
    dsp_ports::MixSceneStore store_{flash_};
    const Slot slot_ = *Slot::make(kSceneSlot);
};

}  // namespace

// uses-cert: stamp GOLD 1EC4-11C4-D840-D082
TEST_F(MixSceneStoreTest, ASlotNeverSavedIsEmpty)
{
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Unread);

    const auto scene = store_.load(slot_);

    ASSERT_TRUE(scene.has_value());
    EXPECT_FALSE(scene->has_value());
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Empty);
}

// uses-cert: stamp GOLD BE0A-9BC4-45F5-FDE6
TEST_F(MixSceneStoreTest, ASavedSceneIsWrittenAtOnceAndComesBack)
{
    ASSERT_TRUE(store_.save(slot_, testScene()).has_value());

    EXPECT_EQ(flash_.state().writes, 1U);
    EXPECT_EQ(stored(), dsp::SceneRecord::encode(testScene()));
    EXPECT_EQ(store_.load(slot_).value(), testScene());
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Saved);
}

// uses-cert: stamp GOLD 90CF-FB26-C9D7-2DE7
TEST_F(MixSceneStoreTest, EverySlotHasItsOwnKey)
{
    const Slot other = *Slot::make(kOtherSceneSlot);

    ASSERT_TRUE(store_.save(other, testScene()).has_value());

    EXPECT_TRUE(flash_.state().values.contains(StoreKey::MixScene8));
    EXPECT_FALSE(store_.load(slot_).value().has_value());
}

// uses-cert: stamp GOLD D193-5A85-2C13-42E0
TEST_F(MixSceneStoreTest, AClearedSlotIsEmpty)
{
    ASSERT_TRUE(store_.save(slot_, testScene()).has_value());

    ASSERT_TRUE(store_.clear(slot_).has_value());

    EXPECT_EQ(store_.condition(slot_), StoredCondition::Empty);
    EXPECT_FALSE(store_.load(slot_).value().has_value());
}

// uses-cert: stamp GOLD 7741-8A04-BE3E-70EA
TEST_F(MixSceneStoreTest, ClearingAnEmptySlotWritesNothing)
{
    ASSERT_TRUE(store_.clear(slot_).has_value());

    EXPECT_EQ(flash_.state().writes, 0U);
}

// uses-cert: stamp GOLD 0FC2-9115-9EA2-5266
TEST_F(MixSceneStoreTest, ACorruptSlotReadsEmptyAndSaysSo)
{
    stored() = record_test::truncated(
        dsp::SceneRecord::encode(testScene()));

    const auto scene = store_.load(slot_);

    ASSERT_TRUE(scene.has_value());
    EXPECT_FALSE(scene->has_value());
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Corrupt);
    ASSERT_TRUE(store_.save(slot_, testScene()).has_value());
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Saved);
}

// uses-cert: stamp GOLD CD01-7044-8263-B14C
TEST_F(MixSceneStoreTest, ANewerRecordIsNeverWrittenOver)
{
    stored() = record_test::resealed(
        dsp::SceneRecord::encode(testScene()),
        dsp::kRecordVersionOffset, record_test::kNewerVersion);
    const auto newer = stored();

    EXPECT_EQ(store_.load(slot_).error(), SlotError::NewerVersion);
    EXPECT_EQ(store_.condition(slot_), StoredCondition::NewerVersion);
    expectReadOnly(SlotError::NewerVersion);
    EXPECT_EQ(stored(), newer);
}

// uses-cert: stamp GOLD 5D85-60A6-694B-52E9
TEST_F(MixSceneStoreTest, AnUnreadableSlotIsNotWrittenOver)
{
    flash_.state().readFailure = StoreError::ReadFailed;

    EXPECT_EQ(store_.load(slot_).error(), SlotError::ReadFailed);
    EXPECT_EQ(store_.condition(slot_), StoredCondition::ReadFailed);
    expectReadOnly(SlotError::ReadFailed);
}

// uses-cert: stamp GOLD E9D4-D340-18A6-500F
TEST_F(MixSceneStoreTest, AValueTooLongForTheStoreIsCorrupt)
{
    flash_.state().readFailure = StoreError::TooLarge;

    EXPECT_FALSE(store_.load(slot_).value().has_value());
    EXPECT_EQ(store_.condition(slot_), StoredCondition::Corrupt);
}

// uses-cert: stamp GOLD 46F7-E67E-1B39-58B0
TEST_F(MixSceneStoreTest, AFailedWriteKeepsWhatWasThere)
{
    ASSERT_TRUE(store_.save(slot_, testScene()).has_value());
    flash_.state().writeFailure = StoreError::WriteFailed;
    const auto other =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);

    EXPECT_EQ(store_.save(slot_, other).error(), SlotError::WriteFailed);
    EXPECT_EQ(store_.clear(slot_).error(), SlotError::WriteFailed);

    EXPECT_EQ(store_.condition(slot_), StoredCondition::Saved);
    EXPECT_EQ(store_.load(slot_).value(), testScene());
}

// uses-cert: stamp GOLD 7EC1-CDD7-AEF3-6B01
TEST_F(MixSceneStoreTest, TheSlotsAreBoundedByTheirType)
{
    EXPECT_FALSE(Slot::make(kSceneSlotBelow).has_value());
    EXPECT_FALSE(Slot::make(kSceneSlotAbove).has_value());
}

// uses-cert: stamp GOLD 72B3-1CA3-CB92-5F1D
TEST_F(MixSceneStoreTest, ASaveAndAHealthReadMayMeet)
{
    std::thread health([this] {
        for (std::size_t round = 0; round < kRounds; ++round) {
            static_cast<void>(store_.condition(slot_));
        }
    });
    std::thread command([this] {
        for (std::size_t round = 0; round < kRounds; ++round) {
            static_cast<void>(store_.clear(slot_));
        }
    });
    for (std::size_t round = 0; round < kRounds; ++round) {
        static_cast<void>(store_.save(slot_, testScene()));
    }
    health.join();
    command.join();

    EXPECT_NE(store_.condition(slot_), StoredCondition::Unread);
}
