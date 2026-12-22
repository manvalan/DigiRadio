// uses-cert: stamp-file GOLD E1D3-CAB7-9237-A532
/// @file
/// Table of the error names.

#include "radio/radio_error_name.hpp"

#include <utility>

#include "radio/radio_health_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 82F4-31E7-6473-EDCD
std::string_view radioErrorName(RadioError error) noexcept
{
    return kRadioErrorNames[std::to_underlying(error)];
}

}  // namespace radio
