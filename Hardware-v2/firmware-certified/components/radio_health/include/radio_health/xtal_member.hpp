// uses-cert: stamp-file GOLD 658B-CDC4-EF4B-4B0B
/// @file
/// The "xtal" member of the radio object.
#pragma once

#include <string>

#include "radio/crystal_resolver.hpp"

namespace radio_health {

/// The crystal as a JSON object: values in use, origin and the state of the
/// two records. Pure.
[[nodiscard]] std::string renderXtalMember(
    const radio::ResolvedCrystal& crystal);

}  // namespace radio_health
