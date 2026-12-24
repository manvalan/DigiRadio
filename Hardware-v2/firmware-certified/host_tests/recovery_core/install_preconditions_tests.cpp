// uses-cert: stamp-file GOLD B447-85C1-4A4E-C03A
/// @file
/// Host tests of the conditions of an installation.

#include <optional>

#include <gtest/gtest.h>

#include "install_fixtures.hpp"
#include "recovery/install_preconditions.hpp"

namespace {

using namespace recovery_test;
using recovery::BoardFacts;
using recovery::InstallInputs;
using recovery::InstallRefusal;
using recovery::InstallStage;

/// Inputs of a first installation on a ready board.
// uses-cert: stamp GOLD C407-69D5-F608-D5C7
InstallInputs readyInputs()
{
    return {readyBoard(), offeredDigest(), std::nullopt, std::nullopt};
}

/// Why the inputs do not let the installation start.
// uses-cert: stamp GOLD A564-AFE2-0E8D-D24F
std::optional<InstallRefusal> refusalOf(const InstallInputs& inputs)
{
    const auto verdict = recovery::InstallPreconditions::check(inputs);
    if (verdict) {
        return std::nullopt;
    }
    return verdict.error();
}

/// Why the board does not let the installation start.
// uses-cert: stamp GOLD 57BF-765E-5097-D8F8
std::optional<InstallRefusal> refusalOf(const BoardFacts& board)
{
    auto inputs = readyInputs();
    inputs.board = board;
    return refusalOf(inputs);
}

// uses-cert: stamp GOLD 2F21-EF94-1905-A8CD
TEST(InstallPreconditions, LetsAReadyBoardInstall)
{
    EXPECT_EQ(refusalOf(readyInputs()), std::nullopt);
}

// uses-cert: stamp GOLD 856E-C907-0186-7D99
TEST(InstallPreconditions, RefusesEverythingItWasNotTold)
{
    EXPECT_EQ(refusalOf(BoardFacts{}), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 673B-C9C4-BCD8-7AC6
TEST(InstallPreconditions, RefusesAnImageOnTrial)
{
    auto board = readyBoard();
    board.running = recovery::ImageTrust::OnTrial;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 8C94-9A59-8193-C2AC
TEST(InstallPreconditions, RefusesWhileTheListeningHourIsOpen)
{
    auto board = readyBoard();
    board.hour = recovery::ListeningHour::Open;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 6716-8098-0F36-2B7F
TEST(InstallPreconditions, RefusesDuringAnUpdate)
{
    auto board = readyBoard();
    board.ota = recovery::OtaGate::Busy;

    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);
}

// uses-cert: stamp GOLD B3CA-D266-F809-1DFC
TEST(InstallPreconditions, RefusesWithTheAnalogSectionOn)
{
    auto board = readyBoard();
    board.analog = recovery::AnalogSection::On;

    EXPECT_EQ(refusalOf(board), InstallRefusal::AudioOn);
}

// uses-cert: stamp GOLD 0A80-0E08-0EB8-AADE
TEST(InstallPreconditions, RefusesWithALowBatteryAndNoInput)
{
    auto board = readyBoard();
    board.power = recovery::PowerSupply::LowWithoutInput;

    EXPECT_EQ(refusalOf(board), InstallRefusal::PowerLow);
}

// uses-cert: stamp GOLD 5F73-6E8B-A39C-5B51
TEST(InstallPreconditions, RefusesWithoutNetwork)
{
    auto board = readyBoard();
    board.network = recovery::NetworkLink::Down;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NoNetwork);
}

// uses-cert: stamp GOLD A335-82FA-4009-CF19
TEST(InstallPreconditions, RefusesWhilePassingToTheSafeImage)
{
    auto board = readyBoard();
    board.safeSwitch = recovery::SafeSwitch::InProgress;

    EXPECT_EQ(refusalOf(board), InstallRefusal::SafeSwitchInProgress);
}

// uses-cert: stamp GOLD DB0D-91CB-E6A6-4128
TEST(InstallPreconditions, SkipsADigestRecordedAsDone)
{
    auto inputs = readyInputs();
    inputs.record = recordOf(offeredDigest(), kOneAttempt, InstallStage::Done);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AlreadyInstalled);
}

// uses-cert: stamp GOLD 53AE-5A45-EA99-F0E4
TEST(InstallPreconditions, SkipsAnImageTheSlotAlreadyHolds)
{
    auto inputs = readyInputs();
    inputs.slotDigest = offeredDigest();
    inputs.record =
        recordOf(offeredDigest(), kAllAttempts, InstallStage::Checking);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AlreadyInstalled);
}

// uses-cert: stamp GOLD 8757-11EC-B442-4089
TEST(InstallPreconditions, InstallsOverASlotThatHoldsAnotherImage)
{
    auto inputs = readyInputs();
    inputs.slotDigest = otherDigest();

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD E03B-2BD1-0A20-E810
TEST(InstallPreconditions, TriesAgainBelowTheLimit)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(offeredDigest(), kOneAttempt, InstallStage::Writing);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD FEA9-7179-2821-B33B
TEST(InstallPreconditions, StopsAfterTheLastTry)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(offeredDigest(), kAllAttempts, InstallStage::Failed);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AttemptsExhausted);
}

// uses-cert: stamp GOLD F6AF-ABC9-E875-9156
TEST(InstallPreconditions, StartsAgainForANewDigest)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(otherDigest(), kAllAttempts, InstallStage::Failed);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD A17E-E2C8-4FCE-8810
TEST(InstallPreconditions, InstallsANewDigestAfterADoneOne)
{
    auto inputs = readyInputs();
    inputs.record = recordOf(otherDigest(), kOneAttempt, InstallStage::Done);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD 2A67-780D-9DB2-38D5
TEST(InstallPreconditions, HasNoLastTryForATouchedSlot)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(inputs.wanted, kAllAttempts, InstallStage::Erasing);
    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AttemptsExhausted);

    inputs.state = recovery::SlotState::Touched;

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

}  // namespace
