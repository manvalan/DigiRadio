// uses-cert: stamp-file GOLD E7DB-5ED8-F289-EA34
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
// uses-cert: stamp GOLD A2CB-D3CB-7B43-B856
class BootControlTest : public OtaFixture {
public:
    /// Board with a production image in each slot.
    // uses-cert: stamp GOLD B6E7-7AAA-0D8E-7518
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

// uses-cert: stamp GOLD B967-6B57-26D1-30A2
TEST_F(BootControlTest, SelectSlotSetsTheBootPartitionOfTheSlot)
{
    installBoard();
    EXPECT_TRUE(control_.selectSlot(boot_shell_test::kOtherSlot).has_value());
    EXPECT_EQ(ota_.state.lastBootTarget, slotRef(kOtherSlotIndex));
    EXPECT_EQ(ota_.state.calls.setBoots, 1);
}

// uses-cert: stamp GOLD 8E4E-563C-DE80-A099
TEST_F(BootControlTest, SelectSlotRejectsIndexOutOfRange)
{
    installBoard();
    const auto selected = control_.selectSlot(boot_shell_test::kMissingSlot);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::InvalidSlot);
    EXPECT_EQ(ota_.state.calls.setBoots, 0);
}

// uses-cert: stamp GOLD E30C-8F8F-FF7D-EA6B
TEST_F(BootControlTest, SelectSlotWithoutPartitionIsInvalid)
{
    installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
    const auto selected = control_.selectSlot(boot_shell_test::kOtherSlot);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::InvalidSlot);
}

// uses-cert: stamp GOLD 04B9-45A5-7D1E-ADA8
TEST_F(BootControlTest, SelectSlotFailureIsActivationFailed)
{
    installBoard();
    ota_.state.writeFaults.setBoot = boot_shell_test::kEspErrInvalidState;
    const auto selected = control_.selectSlot(boot_shell_test::kOtherSlot);
    ASSERT_FALSE(selected.has_value());
    EXPECT_EQ(selected.error(), BootError::ActivationFailed);
}

// uses-cert: stamp GOLD ECC5-7E99-7108-3082
TEST_F(BootControlTest, ConfirmRunningMarksTheImageValid)
{
    EXPECT_TRUE(control_.confirmRunning().has_value());
    EXPECT_EQ(ota_.state.calls.markValids, 1);
}

// uses-cert: stamp GOLD 95A2-4F74-0885-BE69
TEST_F(BootControlTest, ConfirmFailureIsConfirmFailed)
{
    ota_.state.writeFaults.markValid = boot_shell_test::kEspErrInvalidState;
    const auto confirmed = control_.confirmRunning();
    ASSERT_FALSE(confirmed.has_value());
    EXPECT_EQ(confirmed.error(), BootError::ConfirmFailed);
}

// uses-cert: stamp GOLD 7889-094B-41B2-0FC8
TEST_F(BootControlTest, RejectRunningMarksTheImageInvalid)
{
    static_cast<void>(control_.rejectRunning());
    EXPECT_EQ(ota_.state.calls.markInvalids, 1);
}

// uses-cert: stamp GOLD 5167-B3CB-79AE-A7F6
TEST_F(BootControlTest, RejectFailureIsRejectFailed)
{
    ota_.state.writeFaults.markInvalid = boot_shell_test::kEspErrInvalidState;
    const auto rejected = control_.rejectRunning();
    ASSERT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.error(), BootError::RejectFailed);
}

// uses-cert: stamp GOLD 11EB-D5CD-289C-A828
TEST_F(BootControlTest, OnlyConfirmRunningMarksValid)
{
    installBoard();
    static_cast<void>(control_.selectSlot(boot_shell_test::kOtherSlot));
    static_cast<void>(control_.rejectRunning());
    control_.restart();
    EXPECT_EQ(ota_.state.calls.markValids, 0);
}

// uses-cert: stamp GOLD 5103-9802-274C-BA45
TEST_F(BootControlTest, RestartAsksForTheApprovedDelay)
{
    control_.restart();
    ASSERT_EQ(restart_.delays().size(), 1U);
    EXPECT_EQ(restart_.delays().front(), boot::kRestartDelay);
}

// uses-cert: stamp GOLD 5502-20E6-779B-AFAA
TEST_F(BootControlTest, NoCommandWritesAnySlot)
{
    installBoard();
    static_cast<void>(control_.selectSlot(boot_shell_test::kOtherSlot));
    static_cast<void>(control_.confirmRunning());
    static_cast<void>(control_.rejectRunning());
    EXPECT_EQ(flash_.writtenTo(slotRef(kRunningSlotIndex)), 0U);
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

}  // namespace
