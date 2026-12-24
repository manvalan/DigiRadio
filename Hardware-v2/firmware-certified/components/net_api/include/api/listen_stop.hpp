// uses-cert: stamp-file GOLD B0C5-5768-0874-A516
/// @file
/// Port between the stop of a person (app, page, BOOT key) and the ordered
/// switch-off of the analog domain: mute first, then the supplies.
#pragma once

#include <cstdint>
#include <expected>

#include "commands/command_rules.hpp"
#include "core/point.hpp"
#include "platform/platform_error.hpp"

namespace api {

/// Where the stop stands once asked.
enum class ListenStopped : std::uint8_t {
    /// The analog domain was already off: nothing to do.
    AlreadyOff,
    /// The output is muting; the supplies go off at a later tick. The route
    /// answers 202 stopping.
    Stopping,
};

/// What a stop of a person asks.
// uses-cert: stamp GOLD 9ADD-C029-7525-E6F5
class IListenStop {
public:
    /// Lets the concrete stopper release its resources.
    virtual ~IListenStop() = default;

    /// Starts the ordered switch-off and stores the preference Off, as
    /// POST /api/analog/off does. Never waits.
    [[nodiscard]] virtual std::expected<ListenStopped, platform::PlatformError>
    stop(commands::Channel channel, core::Instant<core::ms> now) = 0;

protected:
    /// Only concrete stoppers are built; a stopper is not copied.
    IListenStop() = default;
    IListenStop(const IListenStop&) = delete;
    IListenStop& operator=(const IListenStop&) = delete;
};

}  // namespace api
