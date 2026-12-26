// uses-cert: stamp-file GOLD 9224-1E04-D4BC-CD9B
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
// uses-cert: stamp GOLD F8E7-B631-2CB0-741C
DspVerdict failed(dsp::DspError cause)
{
    return {diag::Outcome::Failed,
            kDspErrorDetails.at(static_cast<std::size_t>(cause)), cause};
}

/// Running: the core must be seen running the firmware's program.
// uses-cert: stamp GOLD D04C-9525-49EF-EAB2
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
// uses-cert: stamp GOLD 65C7-6D01-5DAA-D992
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

/// An instant in the milliseconds of a reading.
// uses-cert: stamp GOLD BBB5-9401-099C-7EBB
std::uint32_t millisecondsOf(dsp::BootInstant at)
{
    return static_cast<std::uint32_t>(at.sinceBoot().count());
}

}  // namespace

// uses-cert: stamp GOLD A1AF-EFCF-313F-8821
DspDiagCheck::DspDiagCheck(const dsp::AudioSnapshot& snapshot,
                           const dsp::IAnalogPower& power) noexcept
    : snapshot_(snapshot), power_(power)
{
    start_.publish(
        diag::makeReading(diag::Outcome::NotRun, kDspStartingDetail));
}

// uses-cert: stamp GOLD D4BA-15C0-0AA3-777D
void DspDiagCheck::watch() noexcept
{
    watching_ = true;
}

// uses-cert: stamp GOLD F494-7A28-9D14-4B20
void DspDiagCheck::reportBadProgram(dsp::BootInstant at)
{
    start_.publish(diag::makeReading(
        diag::Outcome::Failed, kDspBadProgramDetail, millisecondsOf(at)));
}

/// The supply is asked here too: it may have gone since the last status.
// uses-cert: stamp GOLD 9AAA-8BA0-650A-5CF2
diag::Reading DspDiagCheck::read() const
{
    if (!watching_) {
        return start_.read();
    }
    const dsp::DspSnapshot status = snapshot_.latest();
    const DspVerdict verdict = power_.analogOn()
        ? verdictOf(status)
        : DspVerdict{diag::Outcome::NotRun, kDspAnalogOffDetail};
    const DspDetail detail =
        detailOf(verdict, {status.core.words, snapshot_.optical()});
    return diag::makeReading(verdict.outcome, detail.data(),
                             millisecondsOf(status.takenAt));
}

}  // namespace dsp_ports
