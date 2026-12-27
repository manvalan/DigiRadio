// uses-cert: stamp-file GOLD DD8F-0F23-34F8-A150
/// @file
/// A source change refused by the held sound, as the routes answer it.
#pragma once

#include <optional>
#include <utility>

#include "api/port_failure.hpp"
#include "svc/sound_profile_sink.hpp"
#include "svc/source_ports.hpp"

namespace api {

static_assert(std::to_underlying(PortFailure::HeldStandby)
                      - std::to_underlying(PortFailure::HeldStopping)
                  == std::to_underlying(svc::SourceError::HeldStandby)
                      - std::to_underlying(svc::SourceError::HeldStopping),
              "every held route needs its failure");

/// The held failure of a held route; nothing for any other failure.
// uses-cert: stamp GOLD D2CC-F803-66C8-3F15
[[nodiscard]] constexpr std::optional<PortFailure> heldFailureOf(
    svc::SourceError cause) noexcept
{
    if (!svc::isHeld(cause)) {
        return std::nullopt;
    }
    return static_cast<PortFailure>(
        std::to_underlying(PortFailure::HeldStopping)
        + std::to_underlying(cause)
        - std::to_underlying(svc::SourceError::HeldStopping));
}

/// The held failure of a held sink; nothing for any other failure.
// uses-cert: stamp GOLD EEF6-8D56-C53F-D29F
[[nodiscard]] constexpr std::optional<PortFailure> heldFailureOf(
    svc::SinkError cause) noexcept
{
    if (!svc::isHeld(cause)) {
        return std::nullopt;
    }
    return static_cast<PortFailure>(
        std::to_underlying(PortFailure::HeldStopping)
        + std::to_underlying(cause)
        - std::to_underlying(svc::SinkError::HeldStopping));
}

}  // namespace api
