// uses-cert: stamp-file GOLD 5405-3A23-B4B7-7B4C
/// @file
/// Tests of the two crystal records over the NVS and the I2C fakes.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "../radio_core/xtal_record_values.hpp"
#include "../storage_core/fake_eeprom_bus.hpp"
#include "boot_shell/esp_values.hpp"
#include "radio/crystal_resolver.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/unreachable_xtal_record.hpp"

namespace {

/// Where the fake keeps the record.
constexpr char kStored[] = "dr_radio/xtal";

/// Clock and yield of the EEPROM driver: time does not matter to a read.
// uses-cert: stamp GOLD F936-C645-EFCC-0D36
class StillTime final : public storage::IClock, public storage::IYield {
public:
    /// See the interface.
    // uses-cert: stamp GOLD FCE0-8036-AE7A-0EFF
    [[nodiscard]] std::uint32_t nowMs() const override { return 0; }

    /// See the interface.
    // uses-cert: stamp GOLD 7016-D13B-FD98-9D73
    void yieldFor(std::uint32_t) override {}
};

/// The EEPROM driver over the fake device.
// uses-cert: stamp GOLD 3BE6-F5DD-520E-D1C4
struct EepromRig {
    storage_test::FakeEepromBus bus;
    StillTime time;
    storage::Eeprom24 eeprom{{bus, time, time}};
    radio_shell::EepromXtalRecord record{eeprom};

    /// Puts the legacy image at its address.
    // uses-cert: stamp GOLD 8CA1-07B6-1DDA-B208
    void write()
    {
        std::ranges::copy(
            radio_test::kLegacyImage,
            bus.memory().begin() + radio::kLegacyXtalAddress);
    }
};

/// The NVS store over the fake.
// uses-cert: stamp GOLD 24B4-0702-01D5-05DB
struct NvsRig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsXtalStore store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD FCE4-AE74-76C5-536E
TEST(NvsXtalStore, ReadsAbsentWithoutARecord)
{
    const NvsRig rig;
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Absent);
}

// uses-cert: stamp GOLD 310B-96D0-0008-C344
TEST(NvsXtalStore, ReadsBackWhatItSaved)
{
    NvsRig rig;
    ASSERT_TRUE(rig.store.save(radio_test::kRecordParams).has_value());
    EXPECT_EQ(rig.store.read().params(), radio_test::kRecordParams);
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStored), 1U);
    EXPECT_EQ(rig.nvs.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 9459-28FC-41E3-00A1
TEST(NvsXtalStore, ReportsAFailedCommit)
{
    NvsRig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    const auto saved = rig.store.save(radio_test::kRecordParams);
    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), radio::XtalError::SaveFailed);
}

// uses-cert: stamp GOLD 99B8-CCDB-554E-8B60
TEST(NvsXtalStore, TakesATruncatedRecordAsCorrupt)
{
    NvsRig rig;
    rig.nvs.state.blobs.values[kStored] = {1};
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD A7B2-1FD9-CF68-B9F0
TEST(NvsXtalStore, TakesALongerRecordAsCorrupt)
{
    NvsRig rig;
    rig.nvs.state.blobs.values[kStored] = std::vector<std::uint8_t>(
        radio::kXtalRecordBytes + 1);
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD D03A-A47E-B2D9-788A
TEST(NvsXtalStore, TellsAFailedAccessApart)
{
    NvsRig rig;
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Unreadable);
}

// uses-cert: stamp GOLD F45E-6C53-5FEE-62A0
TEST(EepromXtalRecord, ReadsTheLegacyRecordWithoutWriting)
{
    EepromRig rig;
    rig.write();
    EXPECT_EQ(rig.record.read().params(), radio_test::kRecordParams);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD E06A-0D98-1B89-4B4F
TEST(EepromXtalRecord, TakesAFailingBusAsUnreadable)
{
    EepromRig rig;
    rig.bus.faults().reading = platform::PlatformError::Timeout;
    EXPECT_EQ(rig.record.read().state(), radio::RecordState::Unreadable);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD 92BA-D06D-5DC7-4BBB
TEST(CrystalBoot, StartsFromTheEepromWithoutAnNvsRecord)
{
    const NvsRig nvs;
    EepromRig eeprom;
    eeprom.write();
    const auto chosen =
        radio::CrystalResolver(nvs.store, eeprom.record).resolve();
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Eeprom);
    EXPECT_EQ(chosen.params, radio_test::kRecordParams);
}

// uses-cert: stamp GOLD C81F-BD63-5D9E-39E6
TEST(CrystalBoot, FallsBackToTheFactoryValuesWithoutABus)
{
    const NvsRig nvs;
    const radio_shell::UnreachableXtalRecord legacy;
    const auto chosen =
        radio::CrystalResolver(nvs.store, legacy).resolve();
    EXPECT_EQ(chosen.origin, radio::CrystalOrigin::Default);
    EXPECT_EQ(chosen.params, radio::kDefaultPowerUp);
    EXPECT_EQ(chosen.eeprom, radio::RecordState::Unreadable);
}
