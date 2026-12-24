// uses-cert: stamp-file GOLD B176-1286-B2D7-51C6
/// @file
/// The analog state and the use the composition gives the radio.
#include <gtest/gtest.h>

#include "composition/radio_ports.hpp"

namespace {

/// View with a scripted state.
// uses-cert: stamp GOLD E48D-3F28-0C49-216C
class FakeView final : public boot::IAnalogView {
public:
    /// Whether the pins may be used.
    bool on = false;
    /// The power-on now.
    core::PowerEpoch epoch = core::PowerEpoch::first();

    // uses-cert: stamp GOLD DA20-16B9-4024-A68F
    [[nodiscard]] bool analogOn() const override { return on; }

    // uses-cert: stamp GOLD 6AED-8228-F4D0-1B81
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }
};

}  // namespace

// uses-cert: stamp GOLD F017-7822-4588-8BA6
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

// uses-cert: stamp GOLD E26D-4B65-E505-E88F
TEST(RadioUseBeforeSelector, NeverLetsTheFollowingAct)
{
    const composition::RadioUseBeforeSelector use;
    EXPECT_EQ(use.use(), radio::RadioUse::OtherSource);
}
