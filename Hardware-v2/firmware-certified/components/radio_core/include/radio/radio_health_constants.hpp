// uses-cert: stamp-file GOLD 1EA9-6001-0E5B-0BD8
/// @file
/// Names used by the radio health.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "radio/radio_error.hpp"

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
    "unknown_service",
    "busy",
});

static_assert(kRadioErrorNames.size() ==
                  std::to_underlying(kLastRadioError) + 1,
              "every RadioError needs exactly one name");

}  // namespace radio
