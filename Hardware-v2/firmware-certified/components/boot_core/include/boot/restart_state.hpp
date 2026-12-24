// uses-cert: stamp-file GOLD 01CB-2A60-501B-2DAC
/// @file
/// What the boot path knows about a restart that has been asked for.
#pragma once

#include <cstdint>

namespace boot {

/// What has been done about a restart.
enum class RestartState : std::uint8_t {
    /// Nobody has asked for a restart.
    Idle,
    /// The restart task has been asked for and the caller went on.
    Scheduled,
    /// The restart task could not start: the restart ran in the caller.
    Immediate,
};

}  // namespace boot
