// uses-cert: stamp-file GOLD 5A9D-468E-0E4A-C2CB
/// @file
/// Host tests of the window of the format of a blank U3: held on a low
/// battery and while the running image is not confirmed.

#include <gtest/gtest.h>

#include "composition/boot_format_window.hpp"

namespace {

using boot::BootImageState;
using boot::UpdatePower;
using storage::FormatHold;

/// Power that answers what the test set.
// uses-cert: stamp GOLD 66A9-C586-76FF-4AD2
class FakePower final : public boot::IUpdatePower {
public:
    // uses-cert: stamp GOLD B4C7-7CB2-BEBD-654F
    [[nodiscard]] UpdatePower now() const noexcept override
    {
        return answer;
    }

    UpdatePower answer = UpdatePower::Enough;
};

/// Image state that answers what the test set.
// uses-cert: stamp GOLD 1277-303E-18BA-C7AB
class FakeImage final : public boot::IBootStateQuery {
public:
    // uses-cert: stamp GOLD 62FE-A128-64C1-1E73
    [[nodiscard]] BootImageState runningState() const noexcept override
    {
        return answer;
    }

    BootImageState answer = BootImageState::Valid;
};

/// What the window says over the two answers.
// uses-cert: stamp GOLD 5FC7-FB13-5E01-671E
FormatHold holdWith(UpdatePower power, BootImageState image)
{
    FakePower powerSource;
    powerSource.answer = power;
    FakeImage imageSource;
    imageSource.answer = image;
    const composition::BootFormatWindow window{{powerSource, imageSource}};
    return window.now();
}

// uses-cert: stamp GOLD E8D3-E876-0221-43E4
TEST(BootFormatWindow, OpensOnEnoughPowerAndAConfirmedImage)
{
    EXPECT_EQ(holdWith(UpdatePower::Enough, BootImageState::Valid),
              FormatHold::None);
}

// uses-cert: stamp GOLD 186C-2B1A-5360-8915
TEST(BootFormatWindow, HoldsOnALowBattery)
{
    EXPECT_EQ(holdWith(UpdatePower::TooLow, BootImageState::Valid),
              FormatHold::LowPower);
    EXPECT_EQ(holdWith(UpdatePower::TooLow, BootImageState::PendingVerify),
              FormatHold::LowPower);
}

// uses-cert: stamp GOLD 8AAF-D134-1439-9583
TEST(BootFormatWindow, HoldsAnImageOnTrialOrOfUnknownState)
{
    EXPECT_EQ(holdWith(UpdatePower::Enough, BootImageState::PendingVerify),
              FormatHold::ImageOnTrial);
    EXPECT_EQ(holdWith(UpdatePower::Enough, BootImageState::Other),
              FormatHold::ImageOnTrial);
}

}  // namespace
