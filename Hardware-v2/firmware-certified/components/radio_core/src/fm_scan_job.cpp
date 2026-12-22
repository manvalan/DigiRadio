// uses-cert: stamp-file GOLD A22A-6DF9-6A78-42B2
/// @file
/// The two passes.

#include "radio/fm_scan_job.hpp"

namespace radio {

// uses-cert: stamp GOLD 3AD0-376D-E75F-1863
FmScanJob::FmScanJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : hits_(context, request), names_(context, request)
{
}

// uses-cert: stamp GOLD 41A8-DB1A-8B2C-3198
StepStatus FmScanJob::step()
{
    return pass_ == Pass::Stations ? collect() : names_.step();
}

// uses-cert: stamp GOLD 155F-B024-65FC-FB34
void FmScanJob::abort() noexcept
{
    if (pass_ == Pass::Stations) {
        hits_.abort();
        return;
    }
    names_.abort();
}

// uses-cert: stamp GOLD 0A66-36AE-D45B-A095
ScanTally FmScanJob::tally() const noexcept
{
    return pass_ == Pass::Stations ? hits_.tally() : names_.tally();
}

// uses-cert: stamp GOLD 0903-2D0E-68F7-7C7C
StepStatus FmScanJob::collect()
{
    const StepStatus collected = hits_.step();
    if (collected != ScanStep::Done) {
        return collected;
    }
    pass_ = Pass::Names;
    return ScanStep::Continue;
}

}  // namespace radio
