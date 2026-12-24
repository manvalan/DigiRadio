// uses-cert: stamp-file GOLD 5B4B-99E1-D7D5-5022
/// @file
/// Typed values from the numbers the tests know to be valid.
#pragma once

#include <cstddef>

#include "radio/dab_channel.hpp"
#include "svc/preset_index.hpp"

namespace svc_test {

/// The DAB channel at the index.
// uses-cert: stamp GOLD 441B-7DDE-4522-BCCF
[[nodiscard]] inline radio::DabChannel channelOf(std::size_t index)
{
    return *radio::DabChannel::fromIndex(index);
}

/// The position in the station list.
// uses-cert: stamp GOLD D19F-BA1B-DB66-81DF
[[nodiscard]] inline svc::PresetIndex at(std::size_t position)
{
    return *svc::PresetIndex::make(position);
}

}  // namespace svc_test
