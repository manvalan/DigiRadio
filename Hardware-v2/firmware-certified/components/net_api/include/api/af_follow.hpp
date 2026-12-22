// uses-cert: stamp-file GOLD A9F1-3826-0EDD-E004
/// @file
/// Port to the alternate frequency following, given by the owner of the
/// radio.
#pragma once

#include <expected>

#include "api/follow_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// Reads and changes the following. Every method answers within
/// kPortReplyTimeoutMs and never powers the analog section: with it off it
/// answers AnalogOff. What apply() changes is stored and kept over a restart.
// uses-cert: stamp GOLD 3ABB-5E6B-45D8-E8C0
class IAfFollow {
public:
    /// Lets the concrete port release its resources.
    virtual ~IAfFollow() = default;

    /// The counters, from memory: no command reaches the tuner.
    [[nodiscard]] virtual std::expected<AfStatsView, PortFailure> stats()
        const = 0;

    /// Applies the settings the request holds.
    [[nodiscard]] virtual std::expected<void, PortFailure> apply(
        const AfSettings& settings) = 0;
};

}  // namespace api
