// uses-cert: stamp-file GOLD 11F4-26D9-8A74-1E1D
/// @file
/// Port between the listening routes and the analog switch-on: a listening
/// command with the analog domain off asks for the switch-on first.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "commands/command_rules.hpp"
#include "core/point.hpp"
#include "platform/platform_error.hpp"
#include "svc/station.hpp"

namespace api {

/// Where the analog domain stands for a listening command.
enum class ListenStart : std::uint8_t {
    /// The analog domain is on: the route runs the command as before.
    AlreadyOn,
    /// The switch-on is under way: the station is kept and played when the
    /// domain is up; the route answers 202 starting.
    Starting,
};

/// What a listening route asks before it tunes or plays.
// uses-cert: stamp GOLD 33B0-00CB-98FE-3856
class IListenStart {
public:
    /// Lets the concrete starter release its resources.
    virtual ~IListenStart() = default;

    /// Switches the analog domain on when it is off, with the same refusals
    /// as POST /api/analog/on, and keeps the target to resume; no target
    /// resumes the last station. A refusal keeps the last station unchanged.
    [[nodiscard]] virtual std::expected<ListenStart, platform::PlatformError>
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now) = 0;

    /// Tells that a command ran with the domain already on, so the person's
    /// preference is to listen.
    virtual void listened(commands::Channel channel) = 0;

protected:
    /// Only concrete starters are built; a starter is not copied.
    IListenStart() = default;
    IListenStart(const IListenStart&) = delete;
    IListenStart& operator=(const IListenStart&) = delete;
};

}  // namespace api
