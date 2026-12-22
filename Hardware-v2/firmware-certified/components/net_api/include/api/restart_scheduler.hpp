// uses-cert: stamp-file GOLD 20EA-7CAE-5932-D30E
/// @file
/// Port that restarts the radio later, so that the answer goes out first.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "core/quantity.hpp"

namespace api {

/// Schedules a restart of the radio.
// uses-cert: stamp GOLD 12CD-192F-A80C-B196
class IRestartScheduler {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRestartScheduler() = default;

    /// Restarts once the delay has passed; returns at once.
    [[nodiscard]] virtual std::expected<void, PortFailure> restartAfter(
        core::Delay<core::s> delay) = 0;
};

}  // namespace api
