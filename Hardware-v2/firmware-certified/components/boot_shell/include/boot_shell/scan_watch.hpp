// uses-cert: stamp-file GOLD F8C0-D6E0-B433-D1CD
/// @file
/// A scan that was started and runs on its own: where it stands and how to
/// give it up. Shared by every user of the radio scan.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace boot_shell {

/// Where the last scan started stands.
enum class ScanProgress : std::uint8_t {
    /// The radio is still listening.
    Running,
    /// The records are ready.
    Done,
    /// The radio gave the scan up.
    Failed
};

/// What a waiting caller needs of a running scan.
// uses-cert: stamp GOLD 6EAB-C93E-E3B6-FA4E
class IScanWatch {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IScanWatch() = default;

    /// Where the scan stands.
    [[nodiscard]] virtual ScanProgress progress() const = 0;

    /// Lets the radio listen for one step.
    virtual void pause(core::Delay<core::ms> step) = 0;

    /// Gives the scan up and frees what it has found.
    virtual void stop() = 0;
};

/// Waits in short steps for the end of the scan, never past the limit, and
/// gives up one that is not done. The answer is where it stood: Running
/// means that the limit passed.
[[nodiscard]] ScanProgress awaitScan(IScanWatch& scan,
                                     core::Delay<core::ms> limit);

}  // namespace boot_shell
