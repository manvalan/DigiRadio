// uses-cert: stamp-file GOLD 3C05-56AB-AE91-783C
/// @file
/// The crystal job.

#include "radio/crystal_job.hpp"

#include "radio/crystal_math.hpp"
#include "radio/scan_share.hpp"

namespace radio {

// The slot builds the job only for a request with its stations.
// uses-cert: stamp GOLD 8D36-6E1D-5212-F590
CrystalJob::CrystalJob(const ScanContext& context,
                       const CrystalJobParts& parts,
                       const ScanRequest& request) noexcept
    : context_(context),
      parts_(parts),
      budget_{context.clock.now() + request.budget},
      request_(*request.targets.crystal),
      desk_(context.radio, context.delay),
      turns_(desk_, context.delay)
{
    parts_.findings.begin(parts_.settings.powerUp());
    turns_.begin(request_.first);
}

// uses-cert: stamp GOLD C689-0659-3199-4C17
StepStatus CrystalJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    const StationTurn done = turns_.turn();
    if (!done) {
        return ScanStep::Continue;
    }
    if (!*done) {
        return fail(done->error());
    }
    return measured(**done);
}

// uses-cert: stamp GOLD 511A-2BA9-7C6C-665A
void CrystalJob::abort() noexcept
{
    parts_.findings.fail(XtalError::Cancelled);
}

// uses-cert: stamp GOLD 6C33-4CD4-B246-9DA0
ScanTally CrystalJob::tally() const noexcept
{
    return {.steps = course_.stations};
}

// uses-cert: stamp GOLD 6DE0-E622-BE4B-E4FD
StepStatus CrystalJob::measured(core::Deviation<core::ppm> offset)
{
    ++course_.stations;
    const std::size_t all = request_.second ? 2 : 1;
    context_.box.progress(shareOf(course_.stations, all));
    if (!course_.first && request_.second) {
        course_.first = offset;
        turns_.begin(*request_.second);
        return ScanStep::Continue;
    }
    const OffsetResult combined =
        course_.first ? combineStations(*course_.first, offset)
                      : OffsetResult{offset};
    if (!combined) {
        return fail(combined.error());
    }
    return propose(*combined);
}

// uses-cert: stamp GOLD ED80-BE85-DCAB-5CE8
StepStatus CrystalJob::propose(core::Deviation<core::ppm> measured)
{
    const auto proposal =
        proposalOf(parts_.settings.powerUp(), measured,
                   request_.second ? StationCount::Two : StationCount::One);
    if (!proposal) {
        return fail(proposal.error());
    }
    parts_.findings.propose(*proposal);
    return ScanStep::Done;
}

// uses-cert: stamp GOLD 1A73-F40A-3FF8-8709
StepStatus CrystalJob::fail(XtalError error)
{
    parts_.findings.fail(error);
    return ScanStep::Failed;
}

}  // namespace radio
