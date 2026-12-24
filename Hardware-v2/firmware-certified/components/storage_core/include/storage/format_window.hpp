// uses-cert: stamp-file GOLD 0879-3AB6-2039-8822
/// @file
/// Whether the format of a blank U3 may start now: never on a low battery,
/// which could cut it, nor while the running image is still on trial, which
/// may yet be rolled back (filesystem.md, conditions of the Architetto).
#pragma once

#include <cstdint>

#include "storage/ota_state.hpp"

namespace storage {

/// What keeps the format of a blank part waiting, if anything.
enum class FormatHold : std::uint8_t {
    /// The format may start.
    None,
    /// The board runs on a low or critical battery.
    LowPower,
    /// The running image is not confirmed yet.
    ImageOnTrial,
};

/// Tells whether the format of a blank part may start, read when asked.
// uses-cert: stamp GOLD F96F-7D80-F5A6-59AF
class IFormatWindow {
public:
    /// Implementations are released through this interface.
    virtual ~IFormatWindow() = default;

    /// What holds the format now. A query only.
    [[nodiscard]] virtual FormatHold now() const noexcept = 0;
};

/// What the service asks before it mounts or formats. Both outlive it.
// uses-cert: stamp GOLD F25D-E391-25B9-E756
struct FsGuards {
    /// The firmware update: nothing mounts or formats meanwhile.
    const IOtaState& ota;
    /// Power and trial: only the format of a blank part waits for them.
    const IFormatWindow& window;
};

}  // namespace storage
