// uses-cert: stamp-file GOLD 8DC9-8524-5EE7-9FAD
/// @file
/// Work for the long worker that answers no request.
#pragma once

#include <expected>

#include "api/port_failure.hpp"

namespace net_shell {

/// A work that may block and reports by itself, not over HTTP.
// uses-cert: stamp GOLD 4D2B-5F12-704D-0735
class IBackgroundJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~IBackgroundJob() = default;

    /// Does the work, on the task that took it.
    virtual void run() = 0;
};

/// The slot of the long worker as who has a job to run sees it.
// uses-cert: stamp GOLD F2C1-315D-47EB-699C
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
