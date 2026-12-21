// uses-cert: stamp-file GOLD 35F3-6214-C3D4-2C78
/// @file
/// The "radio" member of the health card, written from the radio health.
#pragma once

#include <string>

#include "radio/radio_health.hpp"

namespace radio_health {

/// The health as a JSON object. With the analog side off it holds only
/// "analog":false and the store, when it was inspected. Pure:
/// it reads the value and nothing else.
[[nodiscard]] std::string renderRadioMember(const radio::RadioHealth& health);

}  // namespace radio_health
