// uses-cert: stamp-file GOLD 970F-8165-147A-6D0F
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
// uses-cert: stamp GOLD 0C76-D8AC-C23D-761C
struct Records {
    radio_test::FakeXtalStore nvs;
    radio_test::FakeLegacyXtal eeprom;

    /// What the resolver picks from them.
    // uses-cert: stamp GOLD F37A-1D9B-400F-9149
    [[nodiscard]] radio::ResolvedCrystal pick() const
    {
        return radio::CrystalResolver(nvs, eeprom).resolve();
    }
};

/// Writes the two values in turn.
// uses-cert: stamp GOLD 087D-B176-9DB9-F68A
void churn(radio::CrystalSettings& settings)
{
    for (int turn = 0; turn < radio_test::kChurnTurns; ++turn) {
        settings.tryOut(radio_test::kRecordParams);
        settings.adopt(radio::kDefaultPowerUp);
    }
}

/// Reads while the writer works.
// uses-cert: stamp GOLD 4282-BE2D-CFE2-0637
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

// uses-cert: stamp GOLD B12B-EDA3-E2B7-C9C2
TEST(CrystalResolver, TakesTheFactoryValuesWithoutRecords)
{
    const Records records;
    const auto chosen = records.pick();
    EXPECT_EQ(chosen.params, radio::kDefaultPowerUp);
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Default);
    EXPECT_EQ(chosen.nvs, radio::RecordState::Absent);
}

// uses-cert: stamp GOLD 7E00-DCC9-C008-7A60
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

// uses-cert: stamp GOLD 3279-3D40-3FF9-2BE9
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

// uses-cert: stamp GOLD B8BC-CD62-1F99-A265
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

/// Without the NVS record the EEPROM record comes back, whatever the NVS
/// holds: the values after the factory.
// uses-cert: stamp GOLD E022-49F4-5198-16B1
TEST(CrystalResolver, TheFallbackLeavesTheNvsOut)
{
    Records records;
    records.nvs.held = radio::RecordRead::valid(radio::kDefaultPowerUp);
    records.eeprom.held =
        radio::RecordRead::valid(radio_test::kRecordParams);
    const auto chosen =
        radio::CrystalResolver(records.nvs, records.eeprom).fallback();
    EXPECT_EQ(chosen.params, radio_test::kRecordParams);
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Eeprom);
    EXPECT_EQ(chosen.nvs, radio::RecordState::Absent);
    records.eeprom.held =
        radio::RecordRead::failed(radio::RecordState::Corrupt);
    const auto factory =
        radio::CrystalResolver(records.nvs, records.eeprom).fallback();
    EXPECT_EQ(factory.origin, radio::CrystalOrigin::Default);
    EXPECT_EQ(factory.params, radio::kDefaultPowerUp);
}

// uses-cert: stamp GOLD 90B1-B40D-A03F-C1D1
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

// uses-cert: stamp GOLD 037C-B605-B765-0044
TEST(CrystalSettings, RestoreBringsBackWhatWasInUse)
{
    const Records records;
    radio::CrystalSettings settings(records.pick());
    const auto before = settings.current();
    settings.tryOut(radio_test::kRecordParams);
    settings.restore(before);
    EXPECT_EQ(settings.powerUp(), radio::kDefaultPowerUp);
}

// uses-cert: stamp GOLD A0D9-4A54-A515-CA39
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
