// uses-cert: stamp-file GOLD C414-0392-FDF3-AB28
/// @file
/// The tunes that take a service rig to a band, for the tests that change
/// band.
#pragma once

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "fake_property_register.hpp"
#include "fm_test_constants.hpp"
#include "fm_test_values.hpp"
#include "service_rig.hpp"

namespace radio_test {

/// The tune of the band, from cold or from the other band.
// uses-cert: stamp GOLD 2FCA-33CD-FBC4-48FA
inline radio::RadioCommand tuneTo(radio::Band band)
{
    if (band == radio::Band::Fm) {
        return radio::command::TuneFm{*fmAt(kMidKhz)};
    }
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(kLastIndex)};
}

/// Tunes the band after the chip forgets the values written so far, so
/// that a value read afterwards was written by this tune.
// uses-cert: stamp GOLD 5586-0BE5-8080-A5BB
inline void tuneAfresh(ServiceRig& radio, FakePropertyRegister& chip,
                       radio::Band band)
{
    chip.forget();
    ASSERT_TRUE(radio.service.handle(tuneTo(band)).outcome.has_value());
}

}  // namespace radio_test
