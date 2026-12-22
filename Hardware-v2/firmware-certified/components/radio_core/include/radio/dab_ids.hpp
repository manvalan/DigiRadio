// uses-cert: stamp-file GOLD 2F94-0F16-51C7-D5F4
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
// uses-cert: stamp GOLD 64E1-92DE-5B84-CCC0
struct DabServiceTag {
    using Rep = std::uint32_t;
};

/// Tag of the identifier of an ensemble.
// uses-cert: stamp GOLD 059B-FC76-3AF7-27BB
struct DabEnsembleTag {
    using Rep = std::uint16_t;
};

/// Tag of the identifier of a component of a service.
// uses-cert: stamp GOLD E58C-98D9-7A8E-37F8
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
// uses-cert: stamp GOLD 4880-A1DF-EC00-12CF
[[nodiscard]] constexpr DabComponentIds blankComponents(
    std::index_sequence<Position...>) noexcept
{
    return {(static_cast<void>(Position), DabComponentId{0})...};
}

}  // namespace radio
