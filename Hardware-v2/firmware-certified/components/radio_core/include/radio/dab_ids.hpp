// uses-cert: stamp-file GOLD A0B8-4649-D1FE-7826
/// @file
/// Identifiers of DAB: a service, an ensemble and a component cannot be
/// swapped with each other or with a number.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/id.hpp"
#include "radio/dab_constants.hpp"

namespace radio {

/// Tag of the identifier of a service.
// uses-cert: stamp GOLD E9D6-BB1F-A859-0917
struct DabServiceTag {
    using Rep = std::uint32_t;
};

/// Tag of the identifier of an ensemble.
// uses-cert: stamp GOLD CF01-B528-BE50-45EB
struct DabEnsembleTag {
    using Rep = std::uint16_t;
};

/// Tag of the identifier of a component of a service.
// uses-cert: stamp GOLD 7808-390A-5054-2E8A
struct DabComponentTag {
    using Rep = std::uint32_t;
};

/// Identifier of a service.
using DabServiceId = core::Id<DabServiceTag>;

/// Identifier of an ensemble.
using DabEnsembleId = core::Id<DabEnsembleTag>;

/// Identifier of a component of a service.
using DabComponentId = core::Id<DabComponentTag>;

/// The components of one service record.
using DabComponentIds = std::array<DabComponentId, kMaxDabComponents>;

/// Components that hold identifier zero, one for each position.
template <std::size_t... Position>
// uses-cert: stamp GOLD 9DB1-5A5E-07DB-7CA5
[[nodiscard]] constexpr DabComponentIds blankComponents(
    std::index_sequence<Position...>) noexcept
{
    return {(static_cast<void>(Position), DabComponentId{0})...};
}

}  // namespace radio
