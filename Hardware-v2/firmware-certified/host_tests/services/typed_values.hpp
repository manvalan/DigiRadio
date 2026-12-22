// uses-cert: stamp-file GOLD B39E-F21B-C600-EE25
/// @file
/// Typed values from the numbers the tests know to be valid.
#pragma once

#include <cstddef>

#include "radio/dab_channel.hpp"
#include "svc/preset_index.hpp"

namespace svc_test {

/// The DAB channel at the index.
// uses-cert: stamp GOLD F9E3-A021-FE7F-B479
[[nodiscard]] inline radio::DabChannel channelOf(std::size_t index)
{
    return *radio::DabChannel::fromIndex(index);
}

/// The position in the station list.
// uses-cert: stamp GOLD FD16-2703-0A51-A464
[[nodiscard]] inline svc::PresetIndex at(std::size_t position)
{
    return *svc::PresetIndex::make(position);
}

}  // namespace svc_test
