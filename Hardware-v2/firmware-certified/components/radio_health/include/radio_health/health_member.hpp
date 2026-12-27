// uses-cert: stamp-file GOLD 263F-A07C-D97C-A8B1
/// @file
/// The "radio" member of the health card, written from the radio health.
#pragma once

#include <string>

#include "radio/radio_health.hpp"

namespace radio_health {

/// The health as a JSON object, for the web health route. With the analog
/// side off it holds only "analog":false and the crystal, when known. The
/// store is not in it: it is a part of the group "radio_extra". Pure: it
/// reads the value and nothing else.
[[nodiscard]] std::string renderRadioMember(
    const radio::RadioHealth& health);

}  // namespace radio_health
