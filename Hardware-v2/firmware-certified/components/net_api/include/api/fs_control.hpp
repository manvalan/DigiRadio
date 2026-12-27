// uses-cert: stamp-file GOLD BB81-07D5-73C6-6AB0
/// @file
/// Port through which the HTTP layer asks for a format of the filesystem.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>

#include "platform/explicit_command.hpp"

namespace api {

/// Why a format is refused. Only the format route answers these, with a
/// table of its own.
enum class FsFormatRefusal : std::uint8_t {
    /// The command is not a person's.
    NotAPerson,
    /// There is nothing to format.
    Unavailable,
    /// The volume is mounted: only a missing one is formatted.
    VolumeMounted,
    /// A format is already asked for or running.
    AlreadyRunning,
    /// A firmware update is being received.
    OtaInProgress,
    /// The battery is too low for a format.
    BatteryLow,
};

/// Number of values of FsFormatRefusal: BatteryLow stays the last one.
inline constexpr std::size_t kFsFormatRefusals =
    std::to_underlying(FsFormatRefusal::BatteryLow) + 1;

/// The filesystem, as far as HTTP may change it.
// uses-cert: stamp GOLD 815A-99EB-B739-478C
class IFsControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IFsControl() = default;

    /// Asks for a format of the missing volume, served later, or says why
    /// not. It does not block on the format.
    [[nodiscard]] virtual std::expected<void, FsFormatRefusal> requestFormat(
        const platform::ExplicitCommand& command) = 0;
};

}  // namespace api
