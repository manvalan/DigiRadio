// uses-cert: stamp-file GOLD E063-BF01-9B24-72F7
/// @file
/// Tests of the two crystal records over the NVS and the I2C fakes.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "../radio_core/xtal_record_values.hpp"
#include "../storage_core/fake_eeprom_bus.hpp"
#include "boot_shell/esp_values.hpp"
#include "radio/crystal_factory.hpp"
#include "radio/crystal_resolver.hpp"
#include "radio/crystal_settings.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/unreachable_xtal_record.hpp"

namespace {

/// Where the fake keeps the record.
constexpr char kStored[] = "dr_radio/xtal";

/// Clock and yield of the EEPROM driver: time does not matter to a read.
// uses-cert: stamp GOLD B730-54A1-5F5B-DE99
class StillTime final : public storage::IClock, public storage::IYield {
public:
    /// See the interface.
    // uses-cert: stamp GOLD 7BF3-6C93-D3A4-A0B8
    [[nodiscard]] std::uint32_t nowMs() const override { return 0; }

    /// See the interface.
    // uses-cert: stamp GOLD 4AE5-7A20-6C2E-E1E9
    void yieldFor(std::uint32_t) override {}
};

/// The EEPROM driver over the fake device.
// uses-cert: stamp GOLD 2043-912F-6080-BDA6
struct EepromRig {
    storage_test::FakeEepromBus bus;
    StillTime time;
    storage::Eeprom24 eeprom{{bus, time, time}};
    radio_shell::EepromXtalRecord record{eeprom};

    /// Puts the legacy image at its address.
    // uses-cert: stamp GOLD 9433-10E0-02F3-C060
    void write()
    {
        std::ranges::copy(
            radio_test::kLegacyImage,
            bus.memory().begin() + radio::kLegacyXtalAddress);
    }
};

/// The NVS store over the fake.
// uses-cert: stamp GOLD FF8B-0AA6-EDC0-B8B6
struct NvsRig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsXtalStore store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 324E-9483-7437-D290
TEST(NvsXtalStore, ReadsAbsentWithoutARecord)
{
    const NvsRig rig;
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Absent);
}

// uses-cert: stamp GOLD 388E-84AC-3C3C-5FC1
TEST(NvsXtalStore, ReadsBackWhatItSaved)
{
    NvsRig rig;
    ASSERT_TRUE(rig.store.save(radio_test::kRecordParams).has_value());
    EXPECT_EQ(rig.store.read().params(), radio_test::kRecordParams);
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStored), 1U);
    EXPECT_EQ(rig.nvs.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 60F1-0EC0-111C-101A
TEST(NvsXtalStore, ReportsAFailedCommit)
{
    NvsRig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    const auto saved = rig.store.save(radio_test::kRecordParams);
    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), radio::XtalError::SaveFailed);
}

// uses-cert: stamp GOLD 284E-955D-574D-F8C4
TEST(NvsXtalStore, TakesATruncatedRecordAsCorrupt)
{
    NvsRig rig;
    rig.nvs.state.blobs.values[kStored] = {1};
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 1E05-39D5-E5BF-DF0B
TEST(NvsXtalStore, TakesALongerRecordAsCorrupt)
{
    NvsRig rig;
    rig.nvs.state.blobs.values[kStored] = std::vector<std::uint8_t>(
        radio::kXtalRecordBytes + 1);
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 63B0-61DF-98EC-DE77
TEST(NvsXtalStore, TellsAFailedAccessApart)
{
    NvsRig rig;
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Unreadable);
}

// uses-cert: stamp GOLD 42F5-B684-F5B5-1A85
TEST(EepromXtalRecord, ReadsTheLegacyRecordWithoutWriting)
{
    EepromRig rig;
    rig.write();
    EXPECT_EQ(rig.record.read().params(), radio_test::kRecordParams);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD D0C8-A6BC-854A-5A30
TEST(EepromXtalRecord, TakesAFailingBusAsUnreadable)
{
    EepromRig rig;
    rig.bus.faults().reading = platform::PlatformError::Timeout;
    EXPECT_EQ(rig.record.read().state(), radio::RecordState::Unreadable);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD 0C3E-8117-EA07-A6A8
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

// uses-cert: stamp GOLD CE8D-D3CB-28BF-C424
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

/// The factory of the crystal job erases the key xtal only.
// uses-cert: stamp GOLD A52F-5AD8-9D84-A8AD
TEST(NvsXtalStore, EraseLeavesNoRecord)
{
    NvsRig rig;
    ASSERT_TRUE(rig.store.save(radio_test::kRecordParams).has_value());
    ASSERT_TRUE(rig.store.erase().has_value());
    EXPECT_EQ(rig.store.read().state(), radio::RecordState::Absent);
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStored), 0U);
}

/// An erase that is not durable is told.
// uses-cert: stamp GOLD B351-883C-69AA-9C96
TEST(NvsXtalStore, ReportsAFailedErase)
{
    NvsRig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.erase().error(), radio::XtalError::SaveFailed);
}

/// After the factory the EEPROM record of the start is in use again; the
/// EEPROM is read at the start only and never written.
// uses-cert: stamp GOLD 8F2C-41B1-EB72-8B74
TEST(CrystalBoot, TheFactoryGivesTheEepromRecordBackWithoutWritingIt)
{
    NvsRig nvs;
    EepromRig eeprom;
    eeprom.write();
    ASSERT_TRUE(nvs.store.save(radio::kDefaultPowerUp).has_value());
    const radio::CrystalResolver resolver(nvs.store, eeprom.record);
    radio::CrystalSettings settings(resolver.resolve());
    ASSERT_EQ(settings.current().origin, radio::CrystalOrigin::Nvs);
    radio::CrystalFactory factory(settings, nvs.store, resolver.fallback());
    const std::size_t calls = eeprom.bus.calls();
    ASSERT_TRUE(factory.run().has_value());
    EXPECT_EQ(settings.current().origin, radio::CrystalOrigin::Eeprom);
    EXPECT_EQ(settings.powerUp(), radio_test::kRecordParams);
    EXPECT_EQ(eeprom.bus.calls(), calls);
    EXPECT_TRUE(eeprom.bus.writes().empty());
}
