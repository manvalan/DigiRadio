// uses-cert: stamp-file GOLD C11B-6328-539E-C006
/// @file
/// Which failure of the tuner port each error of the radio is.
#pragma once

#include <array>
#include <utility>

#include "api/port_failure.hpp"
#include "radio/radio_error.hpp"

namespace radio_api {

/// The failures, in the order of RadioError.
constexpr auto kPortFailures = std::to_array<api::PortFailure>({
    api::PortFailure::Timeout,      // Timeout
    api::PortFailure::Unavailable,  // ChipMute
    api::PortFailure::Rejected,     // CommandRejected
    api::PortFailure::Unavailable,  // BadReply
    api::PortFailure::Rejected,     // BadArgument
    api::PortFailure::Unavailable,  // NotReady
    api::PortFailure::Unavailable,  // ImageMissing
    api::PortFailure::Unavailable,  // ImageCorrupt
    api::PortFailure::NotBooted,    // NotBooted
    api::PortFailure::Unavailable,  // WrongBand
    api::PortFailure::Unavailable,  // Bus
    api::PortFailure::Unavailable,  // Gpio
    api::PortFailure::AnalogOff,    // AnalogOff
    api::PortFailure::NotFound,     // UnknownService
    api::PortFailure::Busy,         // Busy
});

static_assert(kPortFailures.size() ==
                  std::to_underlying(radio::kLastRadioError) + 1,
              "every RadioError needs exactly one failure");

}  // namespace radio_api
