// uses-cert: stamp-file GOLD 7AE6-8E79-93AF-E28F
/// @file
/// The analog state and the use the composition gives the radio.
#include <gtest/gtest.h>

#include "composition/radio_ports.hpp"

namespace {

/// View with a scripted state.
// uses-cert: stamp GOLD A385-5CDF-05D8-C61B
class FakeView final : public boot::IAnalogView {
public:
    /// Whether the pins may be used.
    bool on = false;
    /// The power-on now.
    core::PowerEpoch epoch = core::PowerEpoch::first();

    // uses-cert: stamp GOLD CA45-4878-5BB4-366B
    [[nodiscard]] bool analogOn() const override { return on; }

    // uses-cert: stamp GOLD 92ED-B805-F738-7F7F
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }
};

}  // namespace

// uses-cert: stamp GOLD 6A92-D073-4C28-7473
TEST(RadioAnalogState, ReadsTheViewOfTheGate)
{
    FakeView view;
    const composition::RadioAnalogState state{view};
    EXPECT_FALSE(state.analogOn());

    view.on = true;
    view.epoch = view.epoch.next();

    EXPECT_TRUE(state.analogOn());
    EXPECT_EQ(state.powerCycles(), core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD ED54-DE91-179C-87B5
TEST(RadioUseBeforeSelector, NeverLetsTheFollowingAct)
{
    const composition::RadioUseBeforeSelector use;
    EXPECT_EQ(use.use(), radio::RadioUse::OtherSource);
}
