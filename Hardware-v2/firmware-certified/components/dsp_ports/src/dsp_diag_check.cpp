// uses-cert: stamp-file GOLD 2211-0E8D-3E4D-E08D
/// @file
/// The diag check of the DSP, answered from the published status.

#include "dsp_ports/dsp_diag_check.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "dsp_ports/dsp_diag_constants.hpp"

namespace dsp_ports {

namespace {

/// What one status says, before it is stamped with its instant.
// uses-cert: stamp GOLD 4310-B834-6D6A-6FA7
struct Verdict {
    /// What happened.
    diag::Outcome outcome;
    /// Words about it.
    std::string_view detail;
};

/// A failure with the words of its cause.
// uses-cert: stamp GOLD 43D0-61AC-D8F2-A99E
Verdict failed(dsp::DspError cause)
{
    return {diag::Outcome::Failed,
            kDspErrorDetails.at(static_cast<std::size_t>(cause))};
}

/// Running: the core must be seen running the firmware's program.
// uses-cert: stamp GOLD 5910-DF5B-AE9A-6781
Verdict ofRunning(const dsp::DspSnapshot& status)
{
    if (status.core.seen == dsp::CoreSeen::Unknown) {
        return {diag::Outcome::NotRun, kDspStartingDetail};
    }
    if (status.core.seen != dsp::CoreSeen::Running) {
        return failed(dsp::DspError::CoreNotRunning);
    }
    if (!status.audio
        && status.audio.error() == dsp::DspError::ForeignProgram) {
        return failed(dsp::DspError::ForeignProgram);
    }
    if (status.enhancements && status.enhancements->staleCause) {
        return {diag::Outcome::Passed, kDspStaleEnhancementDetail};
    }
    return {diag::Outcome::Passed, diag::kOkDetail};
}

/// The verdict of a status taken with the supply on.
// uses-cert: stamp GOLD 6B01-9CF2-87A3-8452
Verdict verdictOf(const dsp::DspSnapshot& status)
{
    switch (status.state) {
    case dsp::DspState::Running:
        return ofRunning(status);
    case dsp::DspState::Failed:
        return failed(status.lastError.value_or(dsp::DspError::Unhealthy));
    case dsp::DspState::Maintenance:
        return {diag::Outcome::NotRun, kDspMaintenanceDetail};
    case dsp::DspState::AnalogOff:
    case dsp::DspState::Booting:
    case dsp::DspState::Loading:
        break;
    }
    return {diag::Outcome::NotRun, kDspStartingDetail};
}

/// An instant in the milliseconds of a reading.
// uses-cert: stamp GOLD E47F-8219-7B69-6B8F
std::uint32_t millisecondsOf(dsp::BootInstant at)
{
    return static_cast<std::uint32_t>(at.sinceBoot().count());
}

}  // namespace

// uses-cert: stamp GOLD 7E58-877F-32E3-1714
DspDiagCheck::DspDiagCheck(const dsp::AudioSnapshot& snapshot,
                           const dsp::IAnalogPower& power) noexcept
    : snapshot_(snapshot), power_(power)
{
    start_.publish(
        diag::makeReading(diag::Outcome::NotRun, kDspStartingDetail));
}

// uses-cert: stamp GOLD 0DBE-2B01-6485-CB01
void DspDiagCheck::watch() noexcept
{
    watching_ = true;
}

// uses-cert: stamp GOLD E014-6D6E-66FB-22DF
void DspDiagCheck::reportBadProgram(dsp::BootInstant at)
{
    start_.publish(diag::makeReading(
        diag::Outcome::Failed, kDspBadProgramDetail, millisecondsOf(at)));
}

/// The supply is asked here too: it may have gone since the last status.
// uses-cert: stamp GOLD 0447-7BBE-D51B-E8C0
diag::Reading DspDiagCheck::read() const
{
    if (!watching_) {
        return start_.read();
    }
    const dsp::DspSnapshot status = snapshot_.latest();
    const Verdict verdict = power_.analogOn()
        ? verdictOf(status)
        : Verdict{diag::Outcome::NotRun, kDspAnalogOffDetail};
    return diag::makeReading(verdict.outcome, verdict.detail,
                             millisecondsOf(status.takenAt));
}

}  // namespace dsp_ports
