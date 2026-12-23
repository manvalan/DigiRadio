// uses-cert: stamp-file GOLD CA39-4023-DFF0-3E8A
/// @file
/// Work for the long worker that answers no request.
#pragma once

#include <expected>

#include "api/port_failure.hpp"

namespace net_shell {

/// A work that may block and reports by itself, not over HTTP.
// uses-cert: stamp GOLD 1A89-094C-3464-9C42
class IBackgroundJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~IBackgroundJob() = default;

    /// Does the work, on the task that took it.
    virtual void run() = 0;
};

/// The slot of the long worker as who has a job to run sees it.
// uses-cert: stamp GOLD 3E28-CDB6-7829-03BA
class IJobSlot {
public:
    /// Lets the concrete slot release its resources.
    virtual ~IJobSlot() = default;

    /// Takes the job, which must live until it has run, or answers Busy
    /// while another work holds the slot. It never blocks.
    [[nodiscard]] virtual std::expected<void, api::PortFailure> submitJob(
        IBackgroundJob& job) = 0;
};

}  // namespace net_shell
