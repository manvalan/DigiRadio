// uses-cert: stamp-file GOLD DD95-0B1F-A2C7-2392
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
// uses-cert: stamp GOLD DD9F-C939-0335-B07E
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

// uses-cert: stamp GOLD 04B7-E2DB-2615-DAF5
TEST(BoardInstallFacts, AQuietConfirmedBoardMayInstall)
{
    const FakeBoard board;

    EXPECT_EQ(refusalOf(board), std::nullopt);
}

// uses-cert: stamp GOLD 64F3-940B-2539-955F
TEST(BoardInstallFacts, AnImageNotValidMayNot)
{
    FakeBoard board;
    board.read.image.state = boot::BootImageState::PendingVerify;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);

    board.read.image.state = boot::BootImageState::Other;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD D011-ACC3-4A49-0691
TEST(BoardInstallFacts, TheAnalogSectionMustBeOff)
{
    FakeBoard board;
    ASSERT_TRUE(board.domain.gate.enableAnalog(
        power_test::command(), core::Instant<core::ms>{kCommandedAt}));

    EXPECT_EQ(refusalOf(board), InstallRefusal::AudioOn);
}

// uses-cert: stamp GOLD BA19-5486-3C51-2810
TEST(BoardInstallFacts, AnUploadOrAnotherLockIsBusy)
{
    FakeBoard board;
    ASSERT_TRUE(board.claim.claim(recovery_shell::FlashUser::Upload));
    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);

    board.claim.release(recovery_shell::FlashUser::Upload);
    board.domain.gate.lockForOta();
    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);
}

// uses-cert: stamp GOLD DBDA-217C-6D12-FE03
TEST(BoardInstallFacts, ItsOwnLockIsNotBusy)
{
    FakeBoard board;

    board.lock.take();

    EXPECT_EQ(refusalOf(board), std::nullopt);
}

// uses-cert: stamp GOLD 66E2-07FF-7255-2BCC
TEST(BoardInstallFacts, ARestartOrNoNetworkRefuses)
{
    FakeBoard board;
    board.read.control.restarting = boot::RestartState::Scheduled;
    EXPECT_EQ(refusalOf(board), InstallRefusal::SafeSwitchInProgress);

    board.read.control.restarting = boot::RestartState::Idle;
    board.read.wifi.connected = false;
    EXPECT_EQ(refusalOf(board), InstallRefusal::NoNetwork);
}

// uses-cert: stamp GOLD 504B-EA60-8A73-EDFF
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

// uses-cert: stamp GOLD 15CA-ED06-D90D-176A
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
