// uses-cert: stamp-file GOLD 4A16-89D0-75B5-5F16
/// @file
/// The audio test as a job: asked by one task, carried out by another.
///
/// It creates no task. The HTTP layer calls start() and answers at once,
/// has its long worker call work(), and reads status() when asked.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "atest/report.hpp"
#include "atest/runner.hpp"
#include "core/power_epoch.hpp"
#include "svc/source_ports.hpp"

namespace atest {

/// Name of one accepted start.
enum class TestTicket : std::uint32_t {};

/// Where the job is.
enum class TestPhase : std::uint8_t { Idle, Running, Done };

/// Why a start was not accepted: each is a conflict (409).
enum class StartBlock : std::uint8_t {
    /// A test is running.
    Busy,
    /// One test has run since the supply came on.
    AlreadyRun,
    /// The radio may not be tested now.
    NotAdmitted,
};

/// The refusal of a start.
// uses-cert: stamp GOLD 3865-40BC-D5D3-293E
struct StartError {
    /// Its kind.
    StartBlock block;
    /// Set with NotAdmitted.
    std::optional<Refusal> why{};
};

/// The job as it is now.
// uses-cert: stamp GOLD BD07-ECF2-E53F-5F8B
struct AudioTestStatus {
    /// Where it is.
    TestPhase phase = TestPhase::Idle;
    /// The last accepted start.
    std::optional<TestTicket> ticket{};
    /// The result, once Done.
    std::optional<AudioTestReport> report{};
};

/// One test at a time and one for each power-up of the analog supply. Any
/// task may call it; work() must run on a task that may block.
// uses-cert: stamp GOLD 253D-FEA5-B3DA-C5E6
class AudioTestJob {
public:
    /// Both must outlive the job.
    // uses-cert: stamp GOLD AAA6-5A53-2315-B90A
    AudioTestJob(
        AudioTestRunner& runner, const svc::IAnalogStatus& analog) noexcept
        : runner_(runner), analog_(analog) {}

    /// Accepts a test and returns at once, touching nothing.
    [[nodiscard]] std::expected<TestTicket, StartError> start();

    /// Gives an accepted start up before work() took it, for a worker that
    /// could not be asked.
    void cancel(TestTicket ticket);

    /// Carries out the accepted test, if one waits; blocks until it ends.
    void work();

    /// Phase, ticket and result; a query only.
    [[nodiscard]] AudioTestStatus status() const;

private:
    /// What the mutex guards.
    // uses-cert: stamp GOLD 65CD-4986-DC3A-BB47
    struct State {
        /// What status() says.
        AudioTestStatus shown;
        /// True from work() taking the test to its end.
        bool taken = false;
        /// The power-up whose test was carried out.
        std::optional<core::PowerEpoch> usedIn{};
        /// Number of the last ticket.
        std::uint32_t issued = 0;
    };

    [[nodiscard]] std::optional<StartError> blocked() const;
    [[nodiscard]] bool claim();
    void conclude(const AudioTestReport& report, core::PowerEpoch epoch);

    AudioTestRunner& runner_;
    const svc::IAnalogStatus& analog_;
    mutable std::mutex mutex_;
    State state_;
};

}  // namespace atest
