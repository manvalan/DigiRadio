// uses-cert: stamp-file GOLD 76C6-5E6B-5447-638A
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
// uses-cert: stamp GOLD 73BE-DCEB-6C30-B51C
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

}  // namespace

/// The supply is asked here too: it may have gone since the last status.
// uses-cert: stamp GOLD 47F3-9C3E-1078-53A2
diag::Reading DspDiagCheck::read() const
{
    const dsp::DspSnapshot status = snapshot_.latest();
    const Verdict verdict = power_.analogOn()
        ? verdictOf(status)
        : Verdict{diag::Outcome::NotRun, kDspAnalogOffDetail};
    return diag::makeReading(
        verdict.outcome, verdict.detail,
        static_cast<std::uint32_t>(status.takenAt.sinceBoot().count()));
}

}  // namespace dsp_ports
