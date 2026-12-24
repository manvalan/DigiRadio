// uses-cert: stamp-file GOLD 2F8E-E312-155D-2B05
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
// uses-cert: stamp GOLD 8EDA-C18A-E6B5-F67F
InstallInputs readyInputs()
{
    return {readyBoard(), offeredDigest(), std::nullopt, std::nullopt};
}

/// Why the inputs do not let the installation start.
// uses-cert: stamp GOLD 2E60-FE69-F6DC-EBCF
std::optional<InstallRefusal> refusalOf(const InstallInputs& inputs)
{
    const auto verdict = recovery::InstallPreconditions::check(inputs);
    if (verdict) {
        return std::nullopt;
    }
    return verdict.error();
}

/// Why the board does not let the installation start.
// uses-cert: stamp GOLD D5B2-88C1-036A-8FB4
std::optional<InstallRefusal> refusalOf(const BoardFacts& board)
{
    auto inputs = readyInputs();
    inputs.board = board;
    return refusalOf(inputs);
}

// uses-cert: stamp GOLD 792B-E49E-0B28-6F45
TEST(InstallPreconditions, LetsAReadyBoardInstall)
{
    EXPECT_EQ(refusalOf(readyInputs()), std::nullopt);
}

// uses-cert: stamp GOLD 092C-1B08-2203-710F
TEST(InstallPreconditions, RefusesEverythingItWasNotTold)
{
    EXPECT_EQ(refusalOf(BoardFacts{}), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 20BD-AA5E-E127-BE77
TEST(InstallPreconditions, RefusesAnImageOnTrial)
{
    auto board = readyBoard();
    board.running = recovery::ImageTrust::OnTrial;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD BA60-3968-F085-0FA8
TEST(InstallPreconditions, RefusesWhileTheListeningHourIsOpen)
{
    auto board = readyBoard();
    board.hour = recovery::ListeningHour::Open;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NotConfirmed);
}

// uses-cert: stamp GOLD 4D9F-BDC8-4876-BD09
TEST(InstallPreconditions, RefusesDuringAnUpdate)
{
    auto board = readyBoard();
    board.ota = recovery::OtaGate::Busy;

    EXPECT_EQ(refusalOf(board), InstallRefusal::OtaBusy);
}

// uses-cert: stamp GOLD 823D-309F-1167-3EB9
TEST(InstallPreconditions, RefusesWithTheAnalogSectionOn)
{
    auto board = readyBoard();
    board.analog = recovery::AnalogSection::On;

    EXPECT_EQ(refusalOf(board), InstallRefusal::AudioOn);
}

// uses-cert: stamp GOLD C31D-0E3C-A605-4479
TEST(InstallPreconditions, RefusesWithALowBatteryAndNoInput)
{
    auto board = readyBoard();
    board.power = recovery::PowerSupply::LowWithoutInput;

    EXPECT_EQ(refusalOf(board), InstallRefusal::PowerLow);
}

// uses-cert: stamp GOLD 5374-806F-6F0C-D73D
TEST(InstallPreconditions, RefusesWithoutNetwork)
{
    auto board = readyBoard();
    board.network = recovery::NetworkLink::Down;

    EXPECT_EQ(refusalOf(board), InstallRefusal::NoNetwork);
}

// uses-cert: stamp GOLD 30FE-D1A8-B30A-EBC9
TEST(InstallPreconditions, RefusesWhilePassingToTheSafeImage)
{
    auto board = readyBoard();
    board.safeSwitch = recovery::SafeSwitch::InProgress;

    EXPECT_EQ(refusalOf(board), InstallRefusal::SafeSwitchInProgress);
}

// uses-cert: stamp GOLD 80E8-B435-9007-40B4
TEST(InstallPreconditions, SkipsADigestRecordedAsDone)
{
    auto inputs = readyInputs();
    inputs.record = recordOf(offeredDigest(), kOneAttempt, InstallStage::Done);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AlreadyInstalled);
}

// uses-cert: stamp GOLD 116A-2BFA-9D05-884A
TEST(InstallPreconditions, SkipsAnImageTheSlotAlreadyHolds)
{
    auto inputs = readyInputs();
    inputs.slotDigest = offeredDigest();
    inputs.record =
        recordOf(offeredDigest(), kAllAttempts, InstallStage::Checking);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AlreadyInstalled);
}

// uses-cert: stamp GOLD FC70-5126-B031-2D14
TEST(InstallPreconditions, InstallsOverASlotThatHoldsAnotherImage)
{
    auto inputs = readyInputs();
    inputs.slotDigest = otherDigest();

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD 483E-70F6-43D1-765E
TEST(InstallPreconditions, TriesAgainBelowTheLimit)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(offeredDigest(), kOneAttempt, InstallStage::Writing);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD E3AA-C7B1-FE4A-194F
TEST(InstallPreconditions, StopsAfterTheLastTry)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(offeredDigest(), kAllAttempts, InstallStage::Failed);

    EXPECT_EQ(refusalOf(inputs), InstallRefusal::AttemptsExhausted);
}

// uses-cert: stamp GOLD A591-9CA5-3CFB-1391
TEST(InstallPreconditions, StartsAgainForANewDigest)
{
    auto inputs = readyInputs();
    inputs.record =
        recordOf(otherDigest(), kAllAttempts, InstallStage::Failed);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD 7F2C-558E-0023-EAA0
TEST(InstallPreconditions, InstallsANewDigestAfterADoneOne)
{
    auto inputs = readyInputs();
    inputs.record = recordOf(otherDigest(), kOneAttempt, InstallStage::Done);

    EXPECT_EQ(refusalOf(inputs), std::nullopt);
}

// uses-cert: stamp GOLD 24AF-CDE0-DD43-66CA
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
