// uses-cert: stamp-file GOLD 253A-53D2-2E35-9B7E
/// @file
/// Each end of scan reaches the turn that started it, and no other.

#include <gtest/gtest.h>

#include "boot_shell/scan_turn.hpp"

namespace boot_shell_test {
namespace {

using boot_shell::ScanProgress;
using boot_shell::ScanTurn;
using boot_shell::TurnNumber;

/// Takes a turn that is free.
// uses-cert: stamp GOLD 5410-C0B7-5F7C-97AA
TurnNumber takeFree(ScanTurn& turn)
{
    return turn.tryTake().value_or(TurnNumber{0});
}

/// Takes a turn, gives up its scan and returns the radio.
// uses-cert: stamp GOLD 65E0-F6D3-3367-18B8
TurnNumber giveUpOne(ScanTurn& turn)
{
    const TurnNumber number = takeFree(turn);
    turn.oweEnd();
    turn.release();
    return number;
}

// uses-cert: stamp GOLD 0FCD-4E07-B29B-E985
TEST(ScanTurn, numbersEveryTurnAndServesOneAtATime)
{
    ScanTurn turn;
    const TurnNumber first = takeFree(turn);
    EXPECT_FALSE(turn.tryTake().has_value());
    turn.release();
    EXPECT_NE(takeFree(turn), first);
}

// uses-cert: stamp GOLD 4F46-FFB8-22EF-CDD1
TEST(ScanTurn, givesTheEndToTheCurrentTurnOnly)
{
    ScanTurn turn;
    const TurnNumber first = takeFree(turn);
    turn.release();
    const TurnNumber second = takeFree(turn);
    turn.announceEnd(ScanProgress::Done);
    EXPECT_EQ(turn.progress(second), ScanProgress::Done);
    EXPECT_EQ(turn.progress(first), ScanProgress::Running);
}

// uses-cert: stamp GOLD E620-8EA3-8628-664D
TEST(ScanTurn, anOwedEndDoesNotCloseTheNextScan)
{
    ScanTurn turn;
    static_cast<void>(giveUpOne(turn));
    const TurnNumber next = takeFree(turn);
    turn.announceEnd(ScanProgress::Failed);
    EXPECT_EQ(turn.progress(next), ScanProgress::Running);
    turn.announceEnd(ScanProgress::Done);
    EXPECT_EQ(turn.progress(next), ScanProgress::Done);
}

// uses-cert: stamp GOLD 0DB5-107E-D7DF-B6A6
TEST(ScanTurn, anOwedEndBetweenTurnsIsTakenAtOnce)
{
    ScanTurn turn;
    static_cast<void>(giveUpOne(turn));
    turn.announceEnd(ScanProgress::Failed);
    const TurnNumber next = takeFree(turn);
    turn.announceEnd(ScanProgress::Done);
    EXPECT_EQ(turn.progress(next), ScanProgress::Done);
}

/// An end that never exists costs one scan, not every scan after it.
// uses-cert: stamp GOLD 2658-E859-D2CE-A6DB
TEST(ScanTurn, forgivesAnEndThatNeverCame)
{
    ScanTurn turn;
    static_cast<void>(giveUpOne(turn));
    static_cast<void>(takeFree(turn));
    turn.announceEnd(ScanProgress::Done);
    turn.oweEnd();
    turn.release();
    const TurnNumber next = takeFree(turn);
    turn.announceEnd(ScanProgress::Done);
    EXPECT_EQ(turn.progress(next), ScanProgress::Done);
}

}  // namespace
}  // namespace boot_shell_test
