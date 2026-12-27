// uses-cert: stamp-file GOLD 0B1E-0642-AA5B-F0E2
/// @file
/// The two passes.

#include "radio/fm_scan_job.hpp"

namespace radio {

// uses-cert: stamp GOLD 1928-8F28-745B-C1AD
FmScanJob::FmScanJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : hits_(context, request), names_(context, request)
{
}

// uses-cert: stamp GOLD 4D71-8343-9E36-5240
StepStatus FmScanJob::step()
{
    return pass_ == Pass::Stations ? collect() : names_.step();
}

// uses-cert: stamp GOLD E6D6-4D63-8EC9-CC83
void FmScanJob::abort() noexcept
{
    if (pass_ == Pass::Stations) {
        hits_.abort();
        return;
    }
    names_.abort();
}

// uses-cert: stamp GOLD 71E6-C5FE-34AF-E0DF
ScanTally FmScanJob::tally() const noexcept
{
    if (pass_ == Pass::Stations) {
        return hits_.tally();
    }
    // The skips of the first pass count in the end of the scan too.
    ScanTally both = names_.tally();
    const ScanTally first = hits_.tally();
    both.skipped += first.skipped;
    if (!both.fault) {
        both.fault = first.fault;
    }
    return both;
}

// uses-cert: stamp GOLD 65B6-55AD-78DB-D705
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
