// uses-cert: stamp-file GOLD E6A1-533A-0F7E-1B7C
/// @file
/// Tests of the state of the copy as the port of the API names it.
#include <gtest/gtest.h>

#include "composition/safe_network_status_adapter.hpp"

namespace {

using api::SafeNetworkState;
using boot::MirrorOutcome;

/// The state the adapter tells once the job published the outcome.
// uses-cert: stamp GOLD 6C78-7654-BB48-B6AF
SafeNetworkState told(MirrorOutcome outcome)
{
    boot::MirrorStatusCell cell;
    const composition::SafeNetworkStatusAdapter adapter{cell};
    cell.set(outcome);
    return adapter.state();
}

}  // namespace

// uses-cert: stamp GOLD 4908-B259-7AD1-0FCC
TEST(SafeNetworkStatusAdapter, AWrittenCopyIsCopied)
{
    EXPECT_EQ(told(MirrorOutcome::Copied), SafeNetworkState::Copied);
}

// uses-cert: stamp GOLD 7CD7-48D3-80D4-8B56
TEST(SafeNetworkStatusAdapter, ACopyAlreadyHeldIsCopied)
{
    EXPECT_EQ(told(MirrorOutcome::SameAlready), SafeNetworkState::Copied);
}

// uses-cert: stamp GOLD 19AC-CEDA-9754-56A7
TEST(SafeNetworkStatusAdapter, ALinkNotHeldLongEnoughIsNotTried)
{
    EXPECT_EQ(told(MirrorOutcome::NotSettled), SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD 4279-9257-D4FC-459F
TEST(SafeNetworkStatusAdapter, ACopyPutOffByAnUpdateIsNotTried)
{
    EXPECT_EQ(told(MirrorOutcome::OtaInProgress),
              SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD 54BE-AEF0-4ABD-064A
TEST(SafeNetworkStatusAdapter, AFailedWriteIsStoreFailed)
{
    EXPECT_EQ(told(MirrorOutcome::StoreFailed),
              SafeNetworkState::StoreFailed);
}

// uses-cert: stamp GOLD B00E-63CA-DF2D-9E1A
TEST(SafeNetworkStatusAdapter, ALongNameIsSsidTooLong)
{
    EXPECT_EQ(told(MirrorOutcome::SsidTooLong),
              SafeNetworkState::SsidTooLong);
}

// uses-cert: stamp GOLD CC79-AB5F-A8DE-F32C
TEST(SafeNetworkStatusAdapter, AKeyOfSixtyFourBytesIsKeyIsHex64)
{
    EXPECT_EQ(told(MirrorOutcome::KeyIsHex64), SafeNetworkState::KeyIsHex64);
}

/// The network refused for a byte the safe image cannot keep, or for a
/// password of a length it does not take.
// uses-cert: stamp GOLD C47C-79B7-92F3-0EE2
TEST(SafeNetworkStatusAdapter, AnotherRefusalIsValueNotCopyable)
{
    EXPECT_EQ(told(MirrorOutcome::Unfit),
              SafeNetworkState::ValueNotCopyable);
}

// uses-cert: stamp GOLD B49F-D9D0-05AC-39F6
TEST(SafeNetworkStatusAdapter, BeforeAnyCopyItIsNotTried)
{
    const boot::MirrorStatusCell cell;

    EXPECT_EQ(composition::SafeNetworkStatusAdapter{cell}.state(),
              SafeNetworkState::NotTried);
}
