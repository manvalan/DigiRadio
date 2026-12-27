// uses-cert: stamp-file GOLD 416D-2813-7571-04E3
/// @file
/// The "xtal" part of "radio_extra".
#pragma once

#include <string>

#include "radio/crystal_resolver.hpp"

namespace radio_health {

/// The crystal as a JSON object: values in use, origin and the state of the
/// two records. Pure.
[[nodiscard]] std::string renderXtalMember(
    const radio::ResolvedCrystal& crystal);

}  // namespace radio_health
