// uses-cert: stamp-file GOLD 168E-6A43-9427-F8F7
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
};

/// Read-only view of the restore; an alarm waits for Done before it acts.
// uses-cert: stamp GOLD E18B-355A-033C-AABE
class IResumeStatus {
public:
    /// Lets the concrete restore release its resources.
    virtual ~IResumeStatus() = default;

    /// The stage reached.
    [[nodiscard]] virtual ResumeStage stage() const = 0;
};

}  // namespace svc
