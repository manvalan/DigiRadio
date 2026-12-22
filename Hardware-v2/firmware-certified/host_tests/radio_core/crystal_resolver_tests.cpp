// uses-cert: stamp-file GOLD 4AA1-ACE9-36E5-F50E
/// @file
/// Tests of the choice between the records and of the values in use.

#include <gtest/gtest.h>

#include <thread>

#include "fake_xtal_stores.hpp"
#include "radio/crystal_settings.hpp"
#include "xtal_record_values.hpp"
#include "xtal_test_constants.hpp"

namespace {

/// Both records.
// uses-cert: stamp GOLD 8C9B-6BF7-C394-8C2D
struct Records {
    radio_test::FakeXtalStore nvs;
    radio_test::FakeLegacyXtal eeprom;

    /// What the resolver picks from them.
    // uses-cert: stamp GOLD 4838-73AC-5486-121F
    [[nodiscard]] radio::ResolvedCrystal pick() const
    {
        return radio::CrystalResolver(nvs, eeprom).resolve();
    }
};

/// Writes the two values in turn.
// uses-cert: stamp GOLD F579-E128-D292-6242
void churn(radio::CrystalSettings& settings)
{
    for (int turn = 0; turn < radio_test::kChurnTurns; ++turn) {
        settings.tryOut(radio_test::kRecordParams);
        settings.adopt(radio::kDefaultPowerUp);
    }
}

/// Reads while the writer works.
// uses-cert: stamp GOLD CD7E-C2BD-CA03-C119
void watch(const radio::CrystalSettings& settings)
{
    for (int turn = 0; turn < radio_test::kChurnTurns; ++turn) {
        const auto params = settings.powerUp();
        EXPECT_TRUE(params == radio::kDefaultPowerUp ||
                    params == radio_test::kRecordParams);
        static_cast<void>(settings.current());
    }
}

}  // namespace

// uses-cert: stamp GOLD 7BF9-42AF-9CD9-8764
TEST(CrystalResolver, TakesTheFactoryValuesWithoutRecords)
{
    const Records records;
    const auto chosen = records.pick();
    EXPECT_EQ(chosen.params, radio::kDefaultPowerUp);
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Default);
    EXPECT_EQ(chosen.nvs, radio::RecordState::Absent);
}

// uses-cert: stamp GOLD 2B6F-45D6-3B27-AE59
TEST(CrystalResolver, PrefersNvsOverTheEeprom)
{
    Records records;
    records.nvs.held = radio::RecordRead::valid(radio_test::kRecordParams);
    records.eeprom.held = radio::RecordRead::valid(radio::kDefaultPowerUp);
    const auto chosen = records.pick();
    EXPECT_EQ(chosen.params, radio_test::kRecordParams);
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Nvs);
    EXPECT_EQ(chosen.eeprom, radio::RecordState::Valid);
}

// uses-cert: stamp GOLD A713-00ED-003F-B7BD
TEST(CrystalResolver, FallsBackToTheEepromOnACorruptRecord)
{
    Records records;
    records.nvs.held =
        radio::RecordRead::failed(radio::RecordState::Corrupt);
    records.eeprom.held =
        radio::RecordRead::valid(radio_test::kRecordParams);
    const auto chosen = records.pick();
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Eeprom);
    EXPECT_EQ(chosen.params, radio_test::kRecordParams);
    EXPECT_EQ(chosen.nvs, radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD F9D6-BC3C-C091-680B
TEST(CrystalResolver, KeepsTheStatesWhenNeitherIsUsable)
{
    Records records;
    records.nvs.held =
        radio::RecordRead::failed(radio::RecordState::Unreadable);
    records.eeprom.held =
        radio::RecordRead::failed(radio::RecordState::Corrupt);
    const auto chosen = records.pick();
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Default);
    EXPECT_EQ(chosen.nvs, radio::RecordState::Unreadable);
    EXPECT_EQ(chosen.eeprom, radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 7609-E86F-455F-35A3
TEST(CrystalSettings, TrialKeepsTheOriginAndAdoptStoresIt)
{
    const Records records;
    radio::CrystalSettings settings(records.pick());
    settings.tryOut(radio_test::kRecordParams);
    EXPECT_EQ(settings.current().origin, radio::CrystalOrigin::Default);
    settings.adopt(radio_test::kRecordParams);
    EXPECT_EQ(settings.current().origin, radio::CrystalOrigin::Nvs);
    EXPECT_EQ(settings.current().nvs, radio::RecordState::Valid);
}

// uses-cert: stamp GOLD 5471-721C-3CD2-B40A
TEST(CrystalSettings, RestoreBringsBackWhatWasInUse)
{
    const Records records;
    radio::CrystalSettings settings(records.pick());
    const auto before = settings.current();
    settings.tryOut(radio_test::kRecordParams);
    settings.restore(before);
    EXPECT_EQ(settings.powerUp(), radio::kDefaultPowerUp);
}

// uses-cert: stamp GOLD C5F1-D542-6EE0-7A7B
TEST(CrystalSettings, IsReadByTwoTasksWhileOneWrites)
{
    const Records records;
    radio::CrystalSettings settings(records.pick());
    std::thread writer([&] { churn(settings); });
    std::thread first([&] { watch(settings); });
    std::thread second([&] { watch(settings); });
    writer.join();
    first.join();
    second.join();
}
