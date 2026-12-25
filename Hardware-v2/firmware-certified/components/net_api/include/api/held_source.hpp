// uses-cert: stamp-file GOLD C9A1-2F82-C96D-120A
/// @file
/// A source change refused by the held sound, as the routes answer it.
#pragma once

#include <optional>
#include <utility>

#include "api/port_failure.hpp"
#include "svc/source_ports.hpp"

namespace api {

static_assert(std::to_underlying(PortFailure::HeldStandby)
                      - std::to_underlying(PortFailure::HeldStopping)
                  == std::to_underlying(svc::SourceError::HeldStandby)
                      - std::to_underlying(svc::SourceError::HeldStopping),
              "every held route needs its failure");

/// The held failure of a held route; nothing for any other failure.
// uses-cert: stamp GOLD 88C3-100A-DD66-11D3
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

}  // namespace api
