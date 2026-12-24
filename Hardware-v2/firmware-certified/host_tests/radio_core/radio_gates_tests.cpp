// uses-cert: stamp-file GOLD 9B56-474F-B048-4E72
/// @file
/// Host tests of the gates on the reset line and the bus of the chip.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "radio/boot_constants.hpp"
#include "radio/transport_constants.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::Journal;
using radio_test::ServiceRig;
using radio_test::Step;

/// What the journal holds after one assertion of the reset.
const Journal kAsserted = {
    {Step::Rstb, static_cast<std::uint32_t>(radio::kRstbAsserted)}};

/// One status read on the gated bus.
// uses-cert: stamp GOLD 8C45-4EFD-7FE7-11CE
platform::PlatformResult<core::Size<core::bytes>> exchange(
    ServiceRig& rig)
{
    const std::array<std::uint8_t, radio::kCtsReplyBytes> out{};
    std::array<std::uint8_t, radio::kCtsReplyBytes> in{};
    return rig.wires.gates.bus.transfer(out, in);
}

}  // namespace

/// With the section on both levels and the bus go through.
// uses-cert: stamp GOLD B9F6-85DE-C1EC-B6B6
TEST(AnalogGates, LetEverythingThroughWhileOn)
{
    ServiceRig rig;
    auto& rstb = rig.wires.gates.rstb;
    EXPECT_TRUE(rstb.setOutput(radio::kRstbAsserted).has_value());
    EXPECT_TRUE(rstb.setOutput(radio::kRstbReleased).has_value());
    EXPECT_EQ(rig.bench.journal.size(), 2);
    EXPECT_TRUE(exchange(rig).has_value());
    EXPECT_EQ(rig.chip.transfers(), 1);
}

/// With the section off nothing is driven and the reset is never released.
// uses-cert: stamp GOLD 5CB7-479E-0B07-D4B4
TEST(AnalogGates, DriveNothingWhileOff)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    auto& rstb = rig.wires.gates.rstb;
    EXPECT_TRUE(rstb.setOutput(radio::kRstbAsserted).has_value());
    EXPECT_EQ(rstb.setOutput(radio::kRstbReleased).error(),
              platform::PlatformError::NotPowered);
    EXPECT_EQ(exchange(rig).error(), platform::PlatformError::NotPowered);
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// After a new power-on the chip may only be held in reset, until the
/// window is opened again.
// uses-cert: stamp GOLD B970-C266-C781-C653
TEST(AnalogGates, AllowOnlyTheResetAfterANewPowerOn)
{
    ServiceRig rig;
    rig.seams.analog.cycles = rig.seams.analog.cycles.next();
    auto& rstb = rig.wires.gates.rstb;
    EXPECT_FALSE(rstb.setOutput(radio::kRstbReleased).has_value());
    EXPECT_FALSE(exchange(rig).has_value());
    EXPECT_TRUE(rstb.setOutput(radio::kRstbAsserted).has_value());
    EXPECT_EQ(rig.bench.journal, kAsserted);
    rig.wires.gates.window.open();
    EXPECT_TRUE(exchange(rig).has_value());
}

/// Reading and releasing drive nothing, so they always go through.
// uses-cert: stamp GOLD 0037-C286-0010-D5F5
TEST(AnalogGates, ForwardReadAndRelease)
{
    ServiceRig rig;
    rig.seams.analog.on = false;
    EXPECT_TRUE(rig.wires.gates.rstb.readLevel().has_value());
    EXPECT_TRUE(rig.wires.gates.rstb.releaseToHighZ().has_value());
}
