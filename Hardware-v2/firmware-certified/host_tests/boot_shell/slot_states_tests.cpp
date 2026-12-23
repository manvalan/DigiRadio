// uses-cert: stamp-file GOLD 7E41-7163-5B9A-6083
/// @file
/// The states of the OTA slots and the boot slot, read through the seam.

#include <gtest/gtest.h>

#include "boot_shell/esp_slot_states.hpp"
#include "boot_shell/slot_state_codes.hpp"
#include "fake_esp_ota_state_api.hpp"
#include "slot_states_test_constants.hpp"

namespace {

using boot_shell_test::FakeEspOtaStateApi;

const auto kFirst = core::SlotIndex::fixed(core::Id<core::SlotTag>{0});
const auto kSecond = core::SlotIndex::fixed(core::Id<core::SlotTag>{1});

// uses-cert: stamp GOLD FE9B-5D73-4B73-9C92
struct Rig {
    FakeEspOtaStateApi api;
    boot_shell::EspSlotStates states{api};
};

}  // namespace

// uses-cert: stamp GOLD D8BE-2C08-0ACD-7D7C
TEST(SlotStateCodes, EachCodeOfIdfHasItsStateAndOthersHaveNone)
{
    for (const auto& [code, state] : boot_shell_test::kStateRows) {
        EXPECT_EQ(boot_shell::slotStateOfCode(code), state) << code;
    }
}

// uses-cert: stamp GOLD 14A1-4366-74A6-FE13
TEST(EspSlotStates, ReadsTheStateOfEachSlot)
{
    Rig rig;
    rig.api.states[0] = boot_shell_test::kValidCode;
    rig.api.states[1] = boot_shell::kEspOtaImgPendingVerify;

    EXPECT_EQ(rig.states.stateOf(kFirst), boot::SlotState::Valid);
    EXPECT_EQ(rig.states.stateOf(kSecond), boot::SlotState::Pending);
}

// uses-cert: stamp GOLD EDFC-848B-4A36-A8F2
TEST(EspSlotStates, AFailedReadOrNoEntryIsNoState)
{
    Rig rig;
    rig.api.states[0] = std::unexpected(boot_shell::kEspErrNotFound);
    rig.api.states[1] = std::unexpected(boot_shell::kEspFail);

    EXPECT_EQ(rig.states.stateOf(kFirst), std::nullopt);
    EXPECT_EQ(rig.states.stateOf(kSecond), std::nullopt);
}

// uses-cert: stamp GOLD 6D96-736B-E5D4-4D5C
TEST(EspSlotStates, TheBootSlotFollowsTheBootPartition)
{
    Rig rig;
    EXPECT_EQ(rig.states.bootSlot(), kFirst);

    rig.api.boot = boot_shell::subtypeOfSlot(1);

    EXPECT_EQ(rig.states.bootSlot(), kSecond);
}

// uses-cert: stamp GOLD DD55-D1F0-1F68-9620
TEST(EspSlotStates, AnUnreadableOrForeignBootPartitionIsNoSlot)
{
    Rig rig;
    for (const std::optional<std::uint8_t> subtype :
         {std::optional<std::uint8_t>{},
          std::optional{boot_shell_test::kFactorySubtype},
          std::optional{boot_shell_test::kThirdOtaSubtype}}) {
        rig.api.boot = subtype;

        EXPECT_EQ(rig.states.bootSlot(), std::nullopt);
    }
}
