// uses-cert: stamp-file GOLD A477-1B6A-AEFC-A004
/// @file
/// The crystal job.

#include "radio/crystal_job.hpp"

#include "radio/chip_mute.hpp"
#include "radio/crystal_math.hpp"
#include "radio/scan_share.hpp"

namespace radio {

namespace {

/// The share done: the trials, all of them once the search is over, then
/// the stations.
// uses-cert: stamp GOLD 6278-6995-ACF3-47B9
core::Ratio<core::percent> shareOfJob(const CrystalCourse& course,
                                      const CrystalJobRequest& request)
{
    const bool searches = request.trim == TrimChoice::Search;
    const std::size_t trials = searches ? kTrimCandidates : 0;
    const std::size_t tried =
        course.search.trial() ? course.search.points().size() : trials;
    const std::size_t stations = request.second ? 2 : 1;
    return shareOf(tried + course.stations, trials + stations);
}

}  // namespace

// The slot builds the job only for a request with its stations.
// uses-cert: stamp GOLD 5DC2-16BD-7F51-6817
CrystalJob::CrystalJob(const ScanContext& context,
                       const CrystalJobParts& parts,
                       const ScanRequest& request) noexcept
    : context_(context),
      parts_(parts),
      budget_{context.clock.now() + request.budget},
      request_(*request.targets.crystal),
      desk_(context.radio, context.delay),
      turns_(desk_, context.delay),
      course_{TrimSearch(request_.trim, parts.settings.powerUp().trim)}
{
    parts_.findings.begin(parts_.settings.powerUp());
    // Without the search the chip runs with the values in use already.
    course_.booted = request_.trim == TrimChoice::Keep;
    turns_.begin(request_.first);
}

// uses-cert: stamp GOLD 6861-63E5-AC2C-C21B
StepStatus CrystalJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return finish(ScanStep::Partial);
    }
    if (!course_.booted) {
        return boot();
    }
    const StationTurn done = turns_.turn();
    if (!done) {
        return ScanStep::Continue;
    }
    if (!*done) {
        return fail(done->error());
    }
    return course_.search.trial() ? tried(**done) : measured(**done);
}

// uses-cert: stamp GOLD 0CF4-69AE-6604-0D1C
void CrystalJob::abort() noexcept
{
    parts_.findings.fail(XtalError::Cancelled);
    static_cast<void>(finish(ScanStep::Failed));
}

// uses-cert: stamp GOLD 9624-4733-9BEC-A982
ScanTally CrystalJob::tally() const noexcept
{
    return {.steps = course_.search.points().size() + course_.stations};
}

// uses-cert: stamp GOLD 211F-C985-FB2A-80B8
StepStatus CrystalJob::boot()
{
    if (!bootWith(nextValues())) {
        return fail(XtalError::BootFailed);
    }
    muteChip(context_.radio, AudioMute::Muted);
    course_.booted = true;
    turns_.begin(request_.first);
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 7BB4-3DC4-A0BC-D458
RadioStatus CrystalJob::bootWith(const PowerUpParams& values)
{
    const ResolvedCrystal inUse = parts_.settings.current();
    parts_.settings.tryOut(values);
    const RadioStatus booted = desk_.restart(Band::Fm);
    // Only this boot sees the trial: the values in use never change.
    parts_.settings.restore(inUse);
    return booted;
}

// uses-cert: stamp GOLD E996-EBED-3769-1C8F
StepStatus CrystalJob::tried(core::Deviation<core::ppm> offset)
{
    parts_.findings.add({*course_.search.trial(), offset});
    course_.search.note(offset);
    context_.box.progress(shareOfJob(course_, request_));
    course_.booted = false;
    if (course_.search.trial()) {
        return ScanStep::Continue;
    }
    const auto winner = course_.search.winner();
    return winner ? ScanStep::Continue : fail(winner.error());
}

// uses-cert: stamp GOLD ECFF-60EE-74E6-9667
StepStatus CrystalJob::measured(core::Deviation<core::ppm> offset)
{
    ++course_.stations;
    context_.box.progress(shareOfJob(course_, request_));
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

// uses-cert: stamp GOLD D1EE-35D3-26F1-82F0
StepStatus CrystalJob::propose(core::Deviation<core::ppm> measured)
{
    auto proposal =
        proposalOf(nextValues(), measured,
                   request_.second ? StationCount::Two : StationCount::One);
    if (!proposal) {
        return fail(proposal.error());
    }
    proposal->kind = kindOf(proposal->proposed, parts_.settings.powerUp());
    parts_.findings.propose(*proposal);
    return finish(ScanStep::Done);
}

// uses-cert: stamp GOLD 863E-02EF-C999-F5F7
StepStatus CrystalJob::fail(XtalError error)
{
    parts_.findings.fail(error);
    return finish(ScanStep::Failed);
}

// uses-cert: stamp GOLD 19B2-A73B-6516-0F3F
StepStatus CrystalJob::finish(ScanStep step)
{
    if (request_.trim == TrimChoice::Search) {
        // What played comes back from a boot with the values in use.
        static_cast<void>(context_.radio.band.shutdown());
    }
    return step;
}

// uses-cert: stamp GOLD 3419-66BE-E3E1-77B9
PowerUpParams CrystalJob::nextValues() const noexcept
{
    PowerUpParams values = parts_.settings.powerUp();
    // A winner exists once the search is over: tried() ends otherwise.
    values.trim = course_.search.trial().value_or(
        course_.search.winner().value_or(values.trim));
    return values;
}

}  // namespace radio
