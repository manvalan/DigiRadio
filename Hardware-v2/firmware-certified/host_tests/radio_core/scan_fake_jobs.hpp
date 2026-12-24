// uses-cert: stamp-file GOLD 374D-B149-F4DA-0267
/// @file
/// A job the test scripts, and the factory that hands it out.
#pragma once

#include "radio/scan_job.hpp"

namespace radio_test {

/// Says what the test set, and notes what it was asked.
// uses-cert: stamp GOLD C6EB-8A7F-8AC4-345A
class FakeJob final : public radio::IScanJob {
public:
    /// The next step the test set.
    // uses-cert: stamp GOLD 19E5-F125-65EB-F7FD
    radio::StepStatus step() override
    {
        ++turns;
        return next;
    }

    /// Notes the abort.
    // uses-cert: stamp GOLD 9202-E70C-B5F7-B7DF
    void abort() noexcept override { ++aborts; }

    /// The tally the test set.
    // uses-cert: stamp GOLD F942-94C0-B1B2-F5F2
    [[nodiscard]] radio::ScanTally tally() const noexcept override
    {
        return went;
    }

    /// What step() answers.
    radio::ScanStep next = radio::ScanStep::Continue;
    /// What tally() answers.
    radio::ScanTally went{};
    /// Steps asked.
    std::size_t turns = 0;
    /// Aborts asked.
    std::size_t aborts = 0;
};

/// Hands out its one job.
// uses-cert: stamp GOLD EB68-A243-25D9-340D
class FakeJobs final : public radio::IScanJobFactory {
public:
    /// The job.
    // uses-cert: stamp GOLD B8E9-1603-CE2F-D016
    [[nodiscard]] radio::IScanJob* make(const radio::ScanRequest&) override
    {
        return &job;
    }

    /// The job handed out.
    FakeJob job;
};

}  // namespace radio_test
