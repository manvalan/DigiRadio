// uses-cert: stamp-file GOLD 801D-79E2-DF05-AC9C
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

/// A gap of the port, not a wish: it has no value for a network refused for
/// another reason (NUL byte, password of 1..7 or over 64 bytes). Until it
/// has one the adapter tells SsidTooLong, which also keeps the update page
/// from leaving for the safe image.
// uses-cert: stamp GOLD 527B-83A8-0FE2-8F5D
TEST(SafeNetworkStatusAdapter, AnotherRefusalIsProvisionallySsidTooLong)
{
    EXPECT_EQ(told(MirrorOutcome::Unfit), SafeNetworkState::SsidTooLong);
}

// uses-cert: stamp GOLD B49F-D9D0-05AC-39F6
TEST(SafeNetworkStatusAdapter, BeforeAnyCopyItIsNotTried)
{
    const boot::MirrorStatusCell cell;

    EXPECT_EQ(composition::SafeNetworkStatusAdapter{cell}.state(),
              SafeNetworkState::NotTried);
}
