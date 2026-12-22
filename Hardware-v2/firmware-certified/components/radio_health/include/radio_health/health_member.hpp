// uses-cert: stamp-file GOLD 4FAB-E271-214B-75A0
/// @file
/// The "radio" member of the health card, written from the radio health.
#pragma once

#include <string>

#include "radio/radio_health.hpp"

namespace radio_health {

/// The health as a JSON object, for the web health route. With the analog
/// side off it holds only "analog":false, the store, when it was inspected,
/// and the crystal, when known. Pure: it reads the value and nothing else.
[[nodiscard]] std::string renderRadioMember(
    const radio::RadioHealth& health);

}  // namespace radio_health
