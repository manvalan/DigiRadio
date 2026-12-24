// uses-cert: stamp-file GOLD 0C5F-FA27-8C7B-057B
/// @file
/// Table of the error names.

#include "radio/radio_error_name.hpp"

#include <utility>

#include "radio/radio_health_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD C379-77C7-73FC-7AFE
std::string_view radioErrorName(RadioError error) noexcept
{
    return kRadioErrorNames[std::to_underlying(error)];
}

}  // namespace radio
