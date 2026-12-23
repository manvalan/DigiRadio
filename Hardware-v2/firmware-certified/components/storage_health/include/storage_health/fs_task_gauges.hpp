// uses-cert: stamp-file GOLD 42A7-552A-02AF-7461
/// @file
/// What health shows of the two tasks of the filesystem: the fs task and the
/// services task, which mounts.
#pragma once

#include <optional>

#include "boot/heartbeat_monitor.hpp"
#include "core/quantity.hpp"
#include "storage/stack_gauge.hpp"

namespace storage_health {

/// The figures of the tasks; each is empty until it was measured.
// uses-cert: stamp GOLD CBA9-1637-1912-F887
struct FsTaskFigures {
    /// Longest silence of the fs task between two beats.
    std::optional<core::Delay<core::ms>> silenceMax;
    /// Least free stack of the fs task.
    std::optional<core::Size<core::bytes>> stackFreeFs;
    /// Least free stack of the services task.
    std::optional<core::Size<core::bytes>> stackFreeServices;
};

/// The stack marks of the two tasks.
// uses-cert: stamp GOLD 73D7-B13E-2E0A-EF40
struct FsStackMarks {
    /// Sampled by the fs task.
    const storage::StackMark& fsTask;
    /// Sampled by the services task.
    const storage::StackMark& services;
};

/// Reads the figures; it asks no task for anything.
// uses-cert: stamp GOLD 16D4-508D-E928-975E
class FsTaskGauges {
public:
    /// The monitor and the marks must outlive this object.
    // uses-cert: stamp GOLD F9E7-A8B7-8D31-A623
    FsTaskGauges(const boot::HeartbeatMonitor& monitor,
                 const FsStackMarks& marks) noexcept
        : monitor_{monitor}, marks_{marks}
    {
    }

    /// The figures now.
    [[nodiscard]] FsTaskFigures read() const;

private:
    const boot::HeartbeatMonitor& monitor_;
    FsStackMarks marks_;
};

}  // namespace storage_health
