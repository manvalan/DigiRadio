// uses-cert: stamp-file GOLD 0F2A-CDA6-4589-8312
/// @file
/// The records of the radio as main/ composes them (Verifica 1 on Q11e-2):
/// the DAB varactor line of every boot comes from the fe_dab record.

#include <gtest/gtest.h>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "../radio_core/varactor_test_constants.hpp"
#include "../storage_core/fake_eeprom_bus.hpp"
#include "../storage_core/fake_spi_nor.hpp"
#include "radio_stores.hpp"

namespace {

/// The records of main/ over a fake NVS and a fake EEPROM U1.
// uses-cert: stamp GOLD 871B-F62B-2BF8-5E0F
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    storage_test::FakeEepromBus bus;
    storage_test::FakeTime time;
    storage::Eeprom24 eeprom{{bus, time, time}};
    firmware::RadioStores stores{nvs, eeprom};

    /// The DAB line the plan of the next boot sends, through the port the
    /// radio stack is given.
    // uses-cert: stamp GOLD E76B-34D5-6E8B-CA01
    [[nodiscard]] radio::VaractorLine nextBootLine() const
    {
        const radio::IVaractorSource& source = stores.varactor;
        return source.dabLine();
    }
};

/// The line of board 1.
// uses-cert: stamp GOLD C659-F12D-5A38-E259
radio::VaractorLine boardLine()
{
    return *radio::VaractorLine::make(
        {radio_test::kBoardSlope, radio_test::kBoardIntercept});
}

}  // namespace

/// With no record the factory row; a record saved in NVS, as the apply
/// of the curve saves it, is the line of the next boot.
// uses-cert: stamp GOLD 94AB-659D-B95B-0C8C
TEST(RadioStores, TheDabLineOfABootIsTheFeDabRecord)
{
    Rig rig;
    EXPECT_EQ(rig.nextBootLine(), radio::VaractorLine::factory());

    radio_shell::NvsVaractorStore apply{rig.nvs};
    ASSERT_TRUE(apply.save(boardLine()));

    EXPECT_EQ(rig.nextBootLine(), boardLine());
}

/// The factory erase of the record gives the factory row back.
// uses-cert: stamp GOLD 4063-7F91-11F1-1E7E
TEST(RadioStores, AnErasedRecordGivesTheFactoryRowBack)
{
    Rig rig;
    ASSERT_TRUE(rig.stores.dabLine.save(boardLine()));
    ASSERT_TRUE(rig.stores.dabLine.erase());

    EXPECT_EQ(rig.nextBootLine(), radio::VaractorLine::factory());
}
