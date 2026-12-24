// uses-cert: stamp-file GOLD 5BD5-1031-A88F-7861
/// @file
/// Each fact of the board, read from its source.

#include <gtest/gtest.h>

#include "board_fakes.hpp"
#include "person_command.hpp"
#include "recovery/install_preconditions.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;
using recovery::InstallRefusal;

/// Why the board may not install now, if it may not.
// uses-cert: stamp GOLD BAE7-9682-C27C-E45A
std::optional<InstallRefusal> refusalOf(const FakeBoard& board)
{
    const auto passed =
        recovery::InstallPreconditions::checkBoard(board.facts.board());
    if (passed) {
        return std::nullopt;
    }
    return passed.error();
}

}  // namespace

// uses-cert: stamp GOLD 045C-66D8-43FC-CFDF
TEST(BoardInstallFacts, AQuietConfirmedBoardMayInstall)
{
    const FakeBoard board;

    EXPECT_EQ(refusalOf(board), std::nullopt);
}

// uses-cert: stamp GOLD 745C-6B14-B18F-2F8A
TEST(BoardInstallFacts, AnImageNotValidMayNot)
{
    FakeBoard board;
    board.read.image.state = boot::BootImageState::PendingVerify;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);

    board.read.image.state = boot::BootImageState::Other;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 15BB-C565-B353-7679
TEST(BoardInstallFacts, TheAnalogSectionMustBeOff)
{
    FakeBoard board;
    ASSERT_TRUE(board.domain.gate.enableAnalog(
        power_test::command(), core::Instant<core::ms>{kCommandedAt}));

    EXPECT_EQ(refusalOf(board), InstallRefusal::AudioOn);
}

// uses-cert: stamp GOLD 433B-7903-F3B2-B8D2
TEST(BoardInstallFacts, AnUploadOrAnotherLockIsBusy)
{
    FakeBoard board;
    ASSERT_TRUE(board.claim.claim(recovery_shell::FlashUser::Upload));
    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);

    board.claim.release(recovery_shell::FlashUser::Upload);
    board.domain.gate.lockForOta();
    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);
}

// uses-cert: stamp GOLD 59D7-6DF3-A7E8-C505
TEST(BoardInstallFacts, ItsOwnLockIsNotBusy)
{
    FakeBoard board;

    board.lock.take();

    EXPECT_EQ(refusalOf(board), std::nullopt);
}

// uses-cert: stamp GOLD AB92-CE1A-6618-5479
TEST(BoardInstallFacts, ARestartOrNoNetworkRefuses)
{
    FakeBoard board;
    board.read.control.restarting = boot::RestartState::Scheduled;
    EXPECT_EQ(refusalOf(board), InstallRefusal::SafeSwitchInProgress);

    board.read.control.restarting = boot::RestartState::Idle;
    board.read.wifi.connected = false;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NoNetwork);
}

// uses-cert: stamp GOLD A703-B134-B3DB-3796
TEST(BoardInstallFacts, WithoutInputTheBatteryMustReadNormal)
{
    FakeBoard board;
    board.feed(power::VbusPresence::Absent);
    EXPECT_EQ(refusalOf(board), InstallRefusal::PowerLow);

    board.read.power.onBattery(power::BatteryState::Low);
    EXPECT_EQ(refusalOf(board), InstallRefusal::PowerLow);

    board.read.power.onBattery(power::BatteryState::Normal);
    EXPECT_EQ(refusalOf(board), std::nullopt);
}

// uses-cert: stamp GOLD 7CBF-5507-311F-3BF6
TEST(BoardInstallFacts, BeforeThePowerMonitorReadsItRefuses)
{
    FakeBoard board;
    const power::PowerStatusCell unread;
    const recovery_shell::BoardInstallFacts facts{
        {board.read.image, board.read.wifi, board.read.control, unread,
         board.domain.gate, board.lock}};

    EXPECT_EQ(facts.board().power,
              recovery::PowerSupply::LowWithoutInput);
}
