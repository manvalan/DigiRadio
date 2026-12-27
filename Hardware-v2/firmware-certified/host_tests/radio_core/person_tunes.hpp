// uses-cert: stamp-file GOLD E690-7686-9FA8-BDAD
/// @file
/// The tunes a person asks in the tests of the radio service.
#pragma once

#include "dab_test_constants.hpp"
#include "radio/radio_command.hpp"

namespace radio_test {

/// A person tunes the last DAB channel of the plan.
// uses-cert: stamp GOLD EC8C-ACC9-BB9F-D794
inline radio::RadioCommand tuneLastDab()
{
    return radio::command::TuneDab{
        *radio::DabChannel::fromIndex(kLastIndex), radio::TuneOrigin::Person};
}

}  // namespace radio_test
