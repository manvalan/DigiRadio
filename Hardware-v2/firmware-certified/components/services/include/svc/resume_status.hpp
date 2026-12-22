// uses-cert: stamp-file GOLD 9CB9-8E93-111A-18CC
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
