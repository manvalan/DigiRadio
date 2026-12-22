// uses-cert: stamp-file GOLD 9194-E2DA-6E0F-04DC
/// @file
/// The steps every line shares, and the judgement of what they measured.

#include "atest/verdict.hpp"

namespace atest {

namespace {

/// Both channels reach the level.
// uses-cert: stamp GOLD 865C-02FB-E101-8936
bool reaches(const dsp::StereoLevel& seen, core::Level<core::ddBFS> least)
{
    return seen.left >= least && seen.right >= least;
}

/// Both channels fall by kContrast when the source is silenced.
// uses-cert: stamp GOLD D465-FAC4-FC04-D9E0
bool falls(const dsp::StereoLevel& muted, const dsp::StereoLevel& on)
{
    return core::gainBetween(muted.left, on.left) >= kContrast
        && core::gainBetween(muted.right, on.right) >= kContrast;
}

}  // namespace

// uses-cert: stamp GOLD 165A-2093-9C77-6199
LineResult dspResult(dsp::ProbeError cause)
{
    if (cause == dsp::ProbeError::Busy) {
        return LineNotRun{NotRunReason::Busy};
    }
    return LineFail{FailReason::DspError};
}

// uses-cert: stamp GOLD 878C-C0D9-0681-D92E
Step dspStep(const std::expected<void, dsp::ProbeError>& done)
{
    return done.transform_error(dspResult);
}

// uses-cert: stamp GOLD EF95-3F8E-A314-CBEB
Measured measureAfter(const Bench& bench, dsp::StereoMeter meter,
    core::Delay<core::ms> settle)
{
    bench.wait.wait(settle);
    const dsp::ProbeRequest asked{
        meter, kOneKilohertzSpread, core::Delay<core::ms>{0}};
    return bench.dsp.arm(asked)
        .and_then([&bench](dsp::ProbeSlot::Ticket ticket) {
            return bench.dsp.collect(ticket, kProbeTimeout);
        })
        .transform_error(dspResult);
}

// uses-cert: stamp GOLD 290A-7D24-8918-9E65
LineResult judge(
    const Contrasted& measured, core::Level<core::ddBFS> least)
{
    if (!measured) {
        return measured.error();
    }
    if (!reaches(measured->on, least)) {
        return LineFail{FailReason::BelowThreshold, *measured};
    }
    if (measured->muted && !falls(*measured->muted, measured->on)) {
        return LineFail{FailReason::NoContrast, *measured};
    }
    return LinePass{*measured};
}

}  // namespace atest
