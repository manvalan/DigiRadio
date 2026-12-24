// uses-cert: stamp-file GOLD 87E3-93D3-DA4B-1413
/// @file
/// Host tests of the value that says where the boot of the chip stands.

#include <gtest/gtest.h>

#include "radio/boot_state.hpp"

/// A chip that was never booted is off.
// uses-cert: stamp GOLD 2BC9-08FE-5A4E-8EB2
TEST(BootState, StartsOff)
{
    const radio::BootState state;
    EXPECT_EQ(state.phase(), radio::BootPhase::Off);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
    EXPECT_FALSE(state.error().has_value());
}

/// A booted state knows its band only.
// uses-cert: stamp GOLD F6DE-16ED-9BC6-15AA
TEST(BootState, BootedKnowsItsBand)
{
    const auto state = radio::BootState::booted(radio::Band::Dab);
    EXPECT_EQ(state.phase(), radio::BootPhase::Booted);
    EXPECT_TRUE(state.isBooted(radio::Band::Dab));
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}

/// A failed state keeps the reason and is not booted.
// uses-cert: stamp GOLD D827-1463-C346-EF63
TEST(BootState, FailedKeepsTheError)
{
    const auto state =
        radio::BootState::failed(radio::RadioError::ChipMute);
    EXPECT_EQ(state.phase(), radio::BootPhase::Failed);
    EXPECT_EQ(state.error(), radio::RadioError::ChipMute);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}

/// While a boot runs, no band is booted.
// uses-cert: stamp GOLD EF17-2849-A6A8-F4D9
TEST(BootState, BootingIsNotBooted)
{
    const auto state = radio::BootState::booting();
    EXPECT_EQ(state.phase(), radio::BootPhase::Booting);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}
