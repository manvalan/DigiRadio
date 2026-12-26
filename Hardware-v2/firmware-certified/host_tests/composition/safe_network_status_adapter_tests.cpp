// uses-cert: stamp-file GOLD 6930-89EC-A676-1326
/// @file
/// Tests of the state of the copy as the port of the API names it.
#include <gtest/gtest.h>

#include "composition/safe_network_status_adapter.hpp"

namespace {

using api::SafeNetworkState;
using boot::MirrorOutcome;

/// The state the adapter tells once the job published the outcome.
// uses-cert: stamp GOLD 775F-714B-C0F0-F616
SafeNetworkState told(MirrorOutcome outcome)
{
    boot::MirrorStatusCell cell;
    const composition::SafeNetworkStatusAdapter adapter{cell};
    cell.set(outcome);
    return adapter.state();
}

}  // namespace

// uses-cert: stamp GOLD 672D-09EA-EC44-C98E
TEST(SafeNetworkStatusAdapter, AWrittenCopyIsCopied)
{
    EXPECT_EQ(told(MirrorOutcome::Copied), SafeNetworkState::Copied);
}

// uses-cert: stamp GOLD 950F-A7E7-CCD7-B736
TEST(SafeNetworkStatusAdapter, ACopyAlreadyHeldIsCopied)
{
    EXPECT_EQ(told(MirrorOutcome::SameAlready), SafeNetworkState::Copied);
}

// uses-cert: stamp GOLD 60BC-F071-FD9D-39A4
TEST(SafeNetworkStatusAdapter, ALinkNotHeldLongEnoughIsNotTried)
{
    EXPECT_EQ(told(MirrorOutcome::NotSettled), SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD 5696-966C-0ED0-F587
TEST(SafeNetworkStatusAdapter, ACopyPutOffByAnUpdateIsNotTried)
{
    EXPECT_EQ(told(MirrorOutcome::OtaInProgress),
              SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD 7FE5-EFAF-2EFE-5EF0
TEST(SafeNetworkStatusAdapter, AFailedWriteIsStoreFailed)
{
    EXPECT_EQ(told(MirrorOutcome::StoreFailed),
              SafeNetworkState::StoreFailed);
}

// uses-cert: stamp GOLD 1711-1C07-D9E1-DA5A
TEST(SafeNetworkStatusAdapter, ALongNameIsSsidTooLong)
{
    EXPECT_EQ(told(MirrorOutcome::SsidTooLong),
              SafeNetworkState::SsidTooLong);
}

// uses-cert: stamp GOLD 0A82-2DE1-E0E6-BA4D
TEST(SafeNetworkStatusAdapter, AKeyOfSixtyFourBytesIsKeyIsHex64)
{
    EXPECT_EQ(told(MirrorOutcome::KeyIsHex64), SafeNetworkState::KeyIsHex64);
}

/// The network refused for a byte the safe image cannot keep, or for a
/// password of a length it does not take.
// uses-cert: stamp GOLD DA4A-97FC-7204-FFFC
TEST(SafeNetworkStatusAdapter, AnotherRefusalIsValueNotCopyable)
{
    EXPECT_EQ(told(MirrorOutcome::Unfit),
              SafeNetworkState::ValueNotCopyable);
}

// uses-cert: stamp GOLD 2D57-C7AA-39E6-83CD
TEST(SafeNetworkStatusAdapter, BeforeAnyCopyItIsNotTried)
{
    const boot::MirrorStatusCell cell;

    EXPECT_EQ(composition::SafeNetworkStatusAdapter{cell}.state(),
              SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD 0AF4-154C-5633-0F13
TEST(SafeNetworkStatusAdapter, ASafeNetworkThatWasKeptIsNotTried)
{
    EXPECT_EQ(told(MirrorOutcome::SafeKept), SafeNetworkState::NotTried);
}
