// uses-cert: stamp-file GOLD F0E7-0C10-2ED8-1D14
/// @file
/// The "radio" member of the health card, written from the radio health.
#pragma once

#include <string>

#include "radio/radio_health.hpp"

namespace radio_health {

/// The health as a JSON object, for the web health route. With the analog
/// side off it holds only "analog":false. The store and the crystal are not
/// in it: they are parts of the group "radio_extra". Pure: it reads the
/// value and nothing else.
[[nodiscard]] std::string renderRadioMember(
    const radio::RadioHealth& health);

}  // namespace radio_health
