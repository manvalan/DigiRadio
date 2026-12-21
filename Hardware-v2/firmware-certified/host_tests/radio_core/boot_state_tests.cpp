// uses-cert: stamp-file GOLD E419-7661-250F-86AF
/// @file
/// Host tests of the value that says where the boot of the chip stands.

#include <gtest/gtest.h>

#include "radio/boot_state.hpp"

/// A chip that was never booted is off.
// uses-cert: stamp GOLD 4904-55D4-3ED4-368F
TEST(BootState, StartsOff)
{
    const radio::BootState state;
    EXPECT_EQ(state.phase(), radio::BootPhase::Off);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
    EXPECT_FALSE(state.error().has_value());
}

/// A booted state knows its band only.
// uses-cert: stamp GOLD 485A-73DD-3C3D-C3E2
TEST(BootState, BootedKnowsItsBand)
{
    const auto state = radio::BootState::booted(radio::Band::Dab);
    EXPECT_EQ(state.phase(), radio::BootPhase::Booted);
    EXPECT_TRUE(state.isBooted(radio::Band::Dab));
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}

/// A failed state keeps the reason and is not booted.
// uses-cert: stamp GOLD 9E09-8538-3B02-9C21
TEST(BootState, FailedKeepsTheError)
{
    const auto state =
        radio::BootState::failed(radio::RadioError::ChipMute);
    EXPECT_EQ(state.phase(), radio::BootPhase::Failed);
    EXPECT_EQ(state.error(), radio::RadioError::ChipMute);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}

/// While a boot runs, no band is booted.
// uses-cert: stamp GOLD 4352-205F-B9E0-A58F
TEST(BootState, BootingIsNotBooted)
{
    const auto state = radio::BootState::booting();
    EXPECT_EQ(state.phase(), radio::BootPhase::Booting);
    EXPECT_FALSE(state.isBooted(radio::Band::Fm));
}
