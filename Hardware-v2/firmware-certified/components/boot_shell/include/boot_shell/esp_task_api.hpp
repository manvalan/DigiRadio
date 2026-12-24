// uses-cert: stamp-file GOLD 5B51-8EC5-89B0-2BFE
/// @file
/// Seam over the ESP-IDF task calls: start a task, and park the calling one.
#pragma once

#include <cstdint>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Entry point of a task. It receives the context given at creation.
using TaskEntry = void (*)(void* context);

/// Everything the task seam needs to start one task, as one value.
// uses-cert: stamp GOLD E3DA-D3BA-4430-556F
struct TaskSpec {
    /// Function the task runs.
    TaskEntry entry;
    /// Context passed to the entry; it must outlive the task.
    void* context;
    /// Name that identifies the task in the logs.
    const char* name;
    /// Stack size, in words of the target.
    std::uint32_t stackWords;
    /// Scheduling priority of the task.
    std::uint32_t priority;
};

/// Starts and parks tasks. The calls return only their result.
// uses-cert: stamp GOLD D5EE-2F32-2224-6D0C
class IEspTaskApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspTaskApi() = default;

    /// Starts a task described by the spec.
    [[nodiscard]] virtual EspResult<void> createTask(const TaskSpec& spec) = 0;

    /// Suspends the calling task, so that its stack stays alive while the
    /// other tasks run.
    virtual void suspendCurrent() = 0;
};

}  // namespace boot_shell
