// uses-cert: stamp-file GOLD 3F26-0C75-5236-A91B
/// @file
/// Tests of the boot control: each command reaches the OTA seam once, only
/// confirmRunning marks the image valid, and no command writes a slot.
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_error.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "fake_esp_board.hpp"
#include "fake_flash.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::BootError;
using boot_shell_test::kOtherSlotIndex;
using boot_shell_test::kRunningSlotIndex;
using boot_shell_test::OtaFixture;

/// Test fixture: a control over the fake OTA seam and the fake restart.
// uses-cert: stamp GOLD BDC2-063E-86D7-308B
class BootControlTest : public OtaFixture {
public:
    /// Board with a production image in each slot.
    // uses-cert: stamp GOLD 9D58-A30C-5671-479E
    void installBoard()
    {
        installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
        installSlot(kOtherSlotIndex, boot_shell_test::productionImage());
    }

    /// Restart seam that records the delays asked for.
    boot_shell_test::FakeEspRestartApi restart_;

    /// Control under test, over the OTA and restart seams.
    boot_shell::IdfBootControl control_{ota_, restart_};
};

// uses-cert: stamp GOLD 8098-311A-A99A-C749
TEST_F(BootControlTest, SelectSlotSetsTheBootPartitionOfTheSlot)
{
    installBoard();
    EXPECT_TRUE(control_.selectSlot(kOtherSlotIndex).has_value());
    EXPECT_EQ(ota_.state.lastBootTarget, slotRef(kOtherSlotIndex));
    EXPECT_EQ(ota_.state.calls.setBoots, 1);
}

// uses-cert: stamp GOLD 791A-DFB7-9081-E260
TEST_F(BootControlTest, SelectSlotRejectsIndexOutOfRange)
{
    installBoard();
    const auto selected = control_.selectSlot(boot_shell_test::kOutOfRangeSlot);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::InvalidSlot);
    EXPECT_EQ(ota_.state.calls.setBoots, 0);
}

// uses-cert: stamp GOLD BD91-2606-5379-8504
TEST_F(BootControlTest, SelectSlotWithoutPartitionIsInvalid)
{
    installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
    const auto selected = control_.selectSlot(kOtherSlotIndex);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::InvalidSlot);
}

// uses-cert: stamp GOLD BDDD-77E8-878E-2AB6
TEST_F(BootControlTest, SelectSlotFailureIsActivationFailed)
{
    installBoard();
    ota_.state.writeFaults.setBoot = boot_shell_test::kEspErrInvalidState;
    const auto selected = control_.selectSlot(kOtherSlotIndex);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::ActivationFailed);
}

// uses-cert: stamp GOLD E663-8CEB-0FB5-B9ED
TEST_F(BootControlTest, ConfirmRunningMarksTheImageValid)
{
    EXPECT_TRUE(control_.confirmRunning().has_value());
    EXPECT_EQ(ota_.state.calls.markValids, 1);
}

// uses-cert: stamp GOLD 58D4-8A49-61D4-616C
TEST_F(BootControlTest, ConfirmFailureIsConfirmFailed)
{
    ota_.state.writeFaults.markValid = boot_shell_test::kEspErrInvalidState;
    const auto confirmed = control_.confirmRunning();
    ASSERT_FALSE(confirmed.has_value());
    EXPECT_EQ(confirmed.error(), BootError::ConfirmFailed);
}

// uses-cert: stamp GOLD 7C62-AD21-7C03-63CE
TEST_F(BootControlTest, RejectRunningMarksTheImageInvalid)
{
    static_cast<void>(control_.rejectRunning());
    EXPECT_EQ(ota_.state.calls.markInvalids, 1);
}

// uses-cert: stamp GOLD 4589-B697-05F6-66F1
TEST_F(BootControlTest, RejectFailureIsRejectFailed)
{
    ota_.state.writeFaults.markInvalid = boot_shell_test::kEspErrInvalidState;
    const auto rejected = control_.rejectRunning();
    ASSERT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.error(), BootError::RejectFailed);
}

// uses-cert: stamp GOLD 7C9F-6DBD-E574-19B9
TEST_F(BootControlTest, OnlyConfirmRunningMarksValid)
{
    installBoard();
    static_cast<void>(control_.selectSlot(kOtherSlotIndex));
    static_cast<void>(control_.rejectRunning());
    control_.restart();
    EXPECT_EQ(ota_.state.calls.markValids, 0);
}

// uses-cert: stamp GOLD 3515-84BF-E110-C091
TEST_F(BootControlTest, RestartAsksForTheApprovedDelay)
{
    control_.restart();
    ASSERT_EQ(restart_.delays().size(), 1U);
    EXPECT_EQ(restart_.delays().front(), boot::kRestartDelayMs);
}

// uses-cert: stamp GOLD E6D9-F718-B429-5C2F
TEST_F(BootControlTest, NoCommandWritesAnySlot)
{
    installBoard();
    static_cast<void>(control_.selectSlot(kOtherSlotIndex));
    static_cast<void>(control_.confirmRunning());
    static_cast<void>(control_.rejectRunning());
    EXPECT_EQ(flash_.writtenTo(slotRef(kRunningSlotIndex)), 0U);
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

}  // namespace
