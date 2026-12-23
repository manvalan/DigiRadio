// uses-cert: stamp-file GOLD 6650-157B-D4B7-3317
/// @file
/// The diag check of the DSP, answered from the published status.

#include "dsp_ports/dsp_diag_check.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "dsp_ports/dsp_diag_constants.hpp"
#include "dsp_ports/dsp_words_reading.hpp"

namespace dsp_ports {

namespace {

/// A failure with the words of its cause.
// uses-cert: stamp GOLD 290B-359D-DC99-F906
DspVerdict failed(dsp::DspError cause)
{
    return {diag::Outcome::Failed,
            kDspErrorDetails.at(static_cast<std::size_t>(cause)), cause};
}

/// Running: the core must be seen running the firmware's program.
// uses-cert: stamp GOLD 59C1-24B7-7DA0-FE9E
DspVerdict ofRunning(const dsp::DspSnapshot& status)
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
    return {diag::Outcome::Passed, diag::kOkDetail};
}

/// The verdict of a status taken with the supply on.
// uses-cert: stamp GOLD 820F-E2E9-1D1D-718E
DspVerdict verdictOf(const dsp::DspSnapshot& status)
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

/// True for a failure that the words of the chip help to explain.
// uses-cert: stamp GOLD 2482-86BA-D25D-BABA
bool toldByWords(const DspVerdict& verdict)
{
    return verdict.cause == dsp::DspError::CoreNotRunning
        || verdict.cause == dsp::DspError::PllNoLock;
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
// uses-cert: stamp GOLD 5A52-CCCE-6A23-1C52
diag::Reading DspDiagCheck::read() const
{
    if (!watching_) {
        return start_.read();
    }
    const dsp::DspSnapshot status = snapshot_.latest();
    const DspVerdict verdict = power_.analogOn()
        ? verdictOf(status)
        : DspVerdict{diag::Outcome::NotRun, kDspAnalogOffDetail};
    const auto takenAt = millisecondsOf(status.takenAt);
    if (toldByWords(verdict)) {
        return makeWordsReading(verdict, status.core.words, takenAt);
    }
    return diag::makeReading(verdict.outcome, verdict.detail, takenAt);
}

}  // namespace dsp_ports
