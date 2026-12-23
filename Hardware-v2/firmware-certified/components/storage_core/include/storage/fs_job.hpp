// uses-cert: stamp-file GOLD 2791-4DD1-1819-88DF
/// @file
/// The work handed from the services loop to the fs task, and the queue
/// that carries it.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// Which format the fs task has to run.
enum class FsJob : std::uint8_t {
    /// Of a blank part, which nobody had to ask for.
    FormatBlank,
    /// The one a person asked for.
    FormatCommanded,
};

/// The queue of the fs task. One task pushes and another takes.
// uses-cert: stamp GOLD 0884-A7FD-947F-79A3
class IFsJobQueue {
public:
    /// Implementations are released through this interface.
    virtual ~IFsJobQueue() = default;

    /// Hands the job over without waiting; Busy when the queue is full.
    [[nodiscard]] virtual platform::PlatformStatus push(FsJob job) = 0;

    /// The next job, waiting for at most the given time; nothing when none
    /// came.
    [[nodiscard]] virtual std::optional<FsJob> take(
        core::Delay<core::ms> wait) = 0;
};

}  // namespace storage
