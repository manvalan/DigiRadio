// uses-cert: stamp-file GOLD 67D4-2C66-7084-119F
/// @file
/// The "radio" member of the health card, written from the radio health.
#pragma once

#include <string>

#include "radio/radio_health.hpp"
#include "radio_health/radio_detail.hpp"

namespace radio_health {

/// The health as a JSON object. Full: with the analog side off it holds
/// only "analog":false and the store, when it was inspected. Brief: "band",
/// "booted" and "error" ("analog":false in their place with the analog side
/// off; band and booted say that it is on) and the state of the store as a
/// plain text. Pure: it reads the value and nothing else.
[[nodiscard]] std::string renderRadioMember(
    const radio::RadioHealth& health,
    RadioDetail detail = RadioDetail::Full);

}  // namespace radio_health
