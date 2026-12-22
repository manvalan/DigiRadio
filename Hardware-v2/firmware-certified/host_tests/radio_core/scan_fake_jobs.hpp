// uses-cert: stamp-file GOLD C193-6441-3612-8F67
/// @file
/// A job the test scripts, and the factory that hands it out.
#pragma once

#include "radio/scan_job.hpp"

namespace radio_test {

/// Says what the test set, and notes what it was asked.
// uses-cert: stamp GOLD D721-5506-C587-AFD3
class FakeJob final : public radio::IScanJob {
public:
    /// The next step the test set.
    // uses-cert: stamp GOLD 3209-395B-204F-E472
    radio::StepStatus step() override
    {
        ++turns;
        return next;
    }

    /// Notes the abort.
    // uses-cert: stamp GOLD 52BB-3994-BBE9-C2AB
    void abort() noexcept override { ++aborts; }

    /// The tally the test set.
    // uses-cert: stamp GOLD EE6A-0564-CB4A-0155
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
// uses-cert: stamp GOLD 6C07-8C0B-7A45-80DB
class FakeJobs final : public radio::IScanJobFactory {
public:
    /// The job.
    // uses-cert: stamp GOLD 56DB-8383-0ABC-63AD
    [[nodiscard]] radio::IScanJob* make(const radio::ScanRequest&) override
    {
        return &job;
    }

    /// The job handed out.
    FakeJob job;
};

}  // namespace radio_test
