// uses-cert: stamp-file GOLD D9B7-3C33-63A5-0448
/// @file
/// Host tests of the front end switch (0x1712) across band changes: every
/// boot of a band leaves the chip with the value of that band.

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include "dab_test_constants.hpp"
#include "fake_property_register.hpp"
#include "fm_test_values.hpp"
#include "front_end_test_constants.hpp"
#include "service_rig.hpp"

namespace {

/// The tune of the band, from cold or from the other band.
// uses-cert: stamp GOLD 8BB2-511A-E0A2-B8C4
radio::RadioCommand tuneTo(radio::Band band)
{
    if (band == radio::Band::Fm) {
        return radio::command::TuneFm{
            *radio_test::fmAt(radio_test::kMidKhz),
            radio::TuneOrigin::Person};
    }
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex),
        radio::TuneOrigin::Person};
}

/// A radio service whose chip keeps the properties written to it.
// uses-cert: stamp GOLD B86D-4D28-6028-41D6
struct SwitchRig {
    /// Builds the service and hands the register to its chip.
    // uses-cert: stamp GOLD BA32-4C43-4828-6001
    SwitchRig() { radio.chip.replies().air().properties = &chip; }

    /// Tunes the band after forgetting the values written so far, so that
    /// the value read afterwards was written by this tune.
    // uses-cert: stamp GOLD 3D1A-F05F-0829-94B1
    void tune(radio::Band band)
    {
        chip.forget();
        ASSERT_TRUE(radio.service.handle(tuneTo(band)).outcome.has_value());
    }

    /// The value of 0x1712 written since the last tune.
    // uses-cert: stamp GOLD 7907-E703-D91D-F6C1
    [[nodiscard]] std::optional<std::uint16_t> frontEndSwitch() const
    {
        return chip.valueOf(radio_test::kFrontEndConfigId);
    }

    /// The service and its fake chip.
    radio_test::ServiceRig radio;
    /// What the chip holds.
    radio_test::FakePropertyRegister chip;
};

}  // namespace

/// FM, then DAB: the switch opens with FM and closes again with DAB.
// uses-cert: stamp GOLD DED9-E293-2753-461B
TEST(FrontEndSwitch, FmToDabRewritesTheSwitch)
{
    SwitchRig rig;
    rig.tune(radio::Band::Fm);
    EXPECT_EQ(rig.frontEndSwitch(), radio_test::kSwitchOpen);
    rig.tune(radio::Band::Dab);
    EXPECT_EQ(rig.frontEndSwitch(), radio_test::kSwitchClosed);
}

/// DAB, then FM: the switch is closed with DAB and opens with FM.
// uses-cert: stamp GOLD D95C-57DF-0035-3B2D
TEST(FrontEndSwitch, DabToFmRewritesTheSwitch)
{
    SwitchRig rig;
    rig.tune(radio::Band::Dab);
    EXPECT_EQ(rig.frontEndSwitch(), radio_test::kSwitchClosed);
    rig.tune(radio::Band::Fm);
    EXPECT_EQ(rig.frontEndSwitch(), radio_test::kSwitchOpen);
}
