// uses-cert: stamp-file GOLD 059E-372B-0B32-4F40
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

namespace radio {

namespace {

/// What an ended job publishes.
// uses-cert: stamp GOLD 8DC4-DD4D-C884-4017
ScanOutcome outcomeOf(ScanStep step, const ScanTally& tally) noexcept
{
    return {.state = step == ScanStep::Failed ? ScanState::Failed
                                              : ScanState::Done,
            .completeness = step == ScanStep::Partial
                                ? ScanCompleteness::Incomplete
                                : ScanCompleteness::Complete,
            .tally = tally};
}

}  // namespace

// uses-cert: stamp GOLD E7D8-446A-760E-D1C6
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context), jobs_(jobs)
{
}

// uses-cert: stamp GOLD 7AD4-3DEF-40F5-F91A
RadioStatus ScanRunner::start(const ScanRequest& request)
{
    if (job_ != nullptr) {
        return std::unexpected(RadioError::Busy);
    }
    return prepare(request).and_then([&]() -> RadioStatus {
        job_ = jobs_.make(request);
        if (job_ == nullptr) {
            return std::unexpected(RadioError::BadArgument);
        }
        context_.box.begin(request);
        return {};
    });
}

// uses-cert: stamp GOLD 5FAF-8555-19E1-2E96
RadioStatus ScanRunner::advance()
{
    if (job_ == nullptr) {
        return {};
    }
    const ScanStep step = job_->step();
    if (step != ScanStep::Continue) {
        conclude(step);
    }
    return {};
}

// uses-cert: stamp GOLD 1E8F-C327-B9CC-23EE
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD D497-5F3B-21D7-CF34
void ScanRunner::discard()
{
    cancel();
}

// uses-cert: stamp GOLD D3A7-7B17-8CCA-5DB1
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD A6A7-6EFB-D47C-A6D1
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD 7BDD-B170-3E58-4270
RadioStatus ScanRunner::prepare(const ScanRequest& request)
{
    if (request.band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD F0D8-0C8C-1850-231E
void ScanRunner::conclude(ScanStep step)
{
    context_.box.finish(outcomeOf(step, job_->tally()));
    job_ = nullptr;
}

}  // namespace radio
