// uses-cert: stamp-file GOLD 5DBF-80FF-651D-4791
/// @file
/// The audio test as a job.

#include "atest/job.hpp"

namespace atest {

// uses-cert: stamp GOLD 6B82-FEE7-6A55-4C9A
std::expected<TestTicket, StartError> AudioTestJob::start()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (const auto refused = blocked()) {
        return std::unexpected(*refused);
    }
    State& state = state_;
    const TestTicket ticket{++state.issued};
    state.shown = {TestPhase::Running, ticket, std::nullopt};
    return ticket;
}

// uses-cert: stamp GOLD AFB9-5660-CB8A-5C5C
void AudioTestJob::cancel(TestTicket ticket)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!state_.taken && state_.shown.ticket == ticket
        && state_.shown.phase == TestPhase::Running) {
        state_.shown = {};
    }
}

// uses-cert: stamp GOLD 9E93-EE25-D7AA-9DD8
void AudioTestJob::work()
{
    if (!claim()) {
        return;
    }
    const core::PowerEpoch epoch = analog_.powerEpoch();
    conclude(runner_.run(), epoch);
}

// uses-cert: stamp GOLD B7CD-4AEA-1E76-70B1
AudioTestStatus AudioTestJob::status() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return state_.shown;
}

/// Why a start is refused now. The mutex must be held.
// uses-cert: stamp GOLD CF96-5DB5-1F21-2FE8
std::optional<StartError> AudioTestJob::blocked() const
{
    if (state_.shown.phase == TestPhase::Running) {
        return StartError{StartBlock::Busy};
    }
    if (state_.usedIn == analog_.powerEpoch()) {
        return StartError{StartBlock::AlreadyRun};
    }
    if (const auto why = runner_.refusal()) {
        return StartError{StartBlock::NotAdmitted, why};
    }
    return std::nullopt;
}

/// Takes the waiting test for this caller alone.
// uses-cert: stamp GOLD F054-DAAC-47EC-44B5
bool AudioTestJob::claim()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    State& state = state_;
    const bool waiting =
        state.shown.phase == TestPhase::Running && !state.taken;
    state.taken = state.taken || waiting;
    return waiting;
}

/// Keeps the result; a refused test leaves the power-up unused.
// uses-cert: stamp GOLD 7F17-8644-C374-BC6B
void AudioTestJob::conclude(
    const AudioTestReport& report, core::PowerEpoch epoch)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    state_.shown.phase = TestPhase::Done;
    state_.shown.report = report;
    state_.taken = false;
    if (!report.refused) {
        state_.usedIn = epoch;
    }
}

}  // namespace atest
