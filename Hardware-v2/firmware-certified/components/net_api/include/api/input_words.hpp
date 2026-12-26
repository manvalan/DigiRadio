// uses-cert: stamp-file GOLD 809D-E4E9-D9D3-7B8F
/// @file
/// Words of the input of the charger, shared by the battery and the
/// electrical readings.
#pragma once

#include <array>
#include <string_view>

#include "api/battery_management_keys.hpp"

namespace api {

/// Words of InputSource, indexed by its value.
constexpr auto kSourceWords = std::to_array<std::string_view>(
    {tokens::kSourceNone, tokens::kSourceUsbHost, tokens::kSourceAdapter,
     tokens::kSourceOtg, tokens::kSourceOther});

/// Words of InputLimit, indexed by its value.
constexpr auto kLimitWords = std::to_array<std::string_view>(
    {tokens::kLimitNone, tokens::kLimitVoltage, tokens::kLimitCurrent,
     tokens::kLimitBoth});

}  // namespace api
