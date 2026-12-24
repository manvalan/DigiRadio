// uses-cert: stamp-file GOLD B484-665C-8C5E-1050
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
// uses-cert: stamp GOLD E4C0-E1C5-1A61-183C
TurnNumber takeFree(ScanTurn& turn)
{
    return turn.tryTake().value_or(TurnNumber{0});
}

/// Takes a turn, gives up its scan and returns the radio.
// uses-cert: stamp GOLD 3D2A-5D6C-CB3B-C175
TurnNumber giveUpOne(ScanTurn& turn)
{
    const TurnNumber number = takeFree(turn);
    turn.oweEnd();
    turn.release();
    return number;
}

// uses-cert: stamp GOLD 73DA-FA74-1130-88E2
TEST(ScanTurn, numbersEveryTurnAndServesOneAtATime)
{
    ScanTurn turn;
    const TurnNumber first = takeFree(turn);
    EXPECT_FALSE(turn.tryTake().has_value());
    turn.release();
    EXPECT_NE(takeFree(turn), first);
}

// uses-cert: stamp GOLD 9CB7-E8E3-55F7-882E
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

// uses-cert: stamp GOLD 2A98-9870-2BCE-B943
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

// uses-cert: stamp GOLD 3E52-6C91-7EB9-F4BF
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
// uses-cert: stamp GOLD 6909-20B9-AB71-4A5C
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
