// uses-cert: stamp-file GOLD 49A8-DB5D-D7C9-D830
/// @file
/// Names used by the radio health.
#pragma once

#include <array>
#include <string_view>

namespace radio {

/// Names of the errors, in the order of RadioError.
constexpr auto kRadioErrorNames = std::to_array<std::string_view>({
    "timeout",
    "chip_mute",
    "command_rejected",
    "bad_reply",
    "bad_argument",
    "not_ready",
    "image_missing",
    "image_corrupt",
    "not_booted",
    "wrong_band",
    "bus",
    "gpio",
    "analog_off",
});

}  // namespace radio
