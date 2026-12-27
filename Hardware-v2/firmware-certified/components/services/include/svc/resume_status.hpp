// uses-cert: stamp-file GOLD B58A-6547-4475-5419
/// @file
/// Port that tells how far the restore is.
#pragma once

#include <cstdint>

namespace svc {

/// What the restore is doing.
enum class ResumeStage : std::uint8_t {
    WaitingAnalog,
    Source,
    Station,
    Done,
    /// The last station was given up; volume and source are back.
    Failed,
    /// An alarm powered the supply up: only the start-up volume is owed,
    /// the alarm plays its own source and station.
    StartupVolume,
};

/// Read-only view of the restore; an alarm waits for Done before it acts.
// uses-cert: stamp GOLD CB10-5507-DECD-01F9
class IResumeStatus {
public:
    /// Lets the concrete restore release its resources.
    virtual ~IResumeStatus() = default;

    /// The stage reached.
    [[nodiscard]] virtual ResumeStage stage() const = 0;
};

}  // namespace svc
