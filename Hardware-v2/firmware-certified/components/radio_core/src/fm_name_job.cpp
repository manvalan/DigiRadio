// uses-cert: stamp-file GOLD 689C-F572-5859-DCB6
/// @file
/// The reading of the names.

#include "radio/fm_name_job.hpp"

#include <array>

#include "radio/fm_constants.hpp"

namespace radio {

namespace {

/// Share of the progress of a number of stations read out of all.
// uses-cert: stamp GOLD 64B9-9283-D1ED-6F62
core::Ratio<core::percent> namedShare(std::size_t read, std::size_t all)
{
    const auto rest = kScanWholePercent - kScanCollectPercent;
    const auto done = static_cast<std::int32_t>(read) * rest /
                      static_cast<std::int32_t>(all);
    return core::Ratio<core::percent>{kScanCollectPercent + done};
}

/// The order of the listed stations; a Find examines at most its limit.
// uses-cert: stamp GOLD D726-6480-CEE4-96DE
NameOrder orderFor(const IScanSource& source, const ScanRequest& request)
{
    NameOrder order;
    order.plan(source);
    if (request.kind == ScanKind::Find) {
        order.limit(request.limit.value());
    }
    return order;
}

}  // namespace

// uses-cert: stamp GOLD B36C-3F0B-35A6-31F2
FmNameJob::FmNameJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : context_(context),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 945E-632C-E503-D7B4
StepStatus FmNameJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    if (!order_) {
        order_ = orderFor(context_.box, request_);
    }
    if (visit_) {
        return listen();
    }
    return order_->next() ? open() : skips_.verdict(ScanStep::Done);
}

// uses-cert: stamp GOLD F656-09E7-9BE8-DD4F
void FmNameJob::abort() noexcept
{
    visit_.reset();
}

// uses-cert: stamp GOLD CB3D-008A-B3A1-9ABF
ScanTally FmNameJob::tally() const noexcept
{
    return {.steps = order_ ? order_->visited() : 0,
            .skipped = skips_.skipped(),
            .fault = skips_.lastFault(),
            .match = match_};
}

// uses-cert: stamp GOLD 0B8F-CC11-0AB8-35A2
StepStatus FmNameJob::open()
{
    const std::size_t place = *order_->next();
    std::array<std::optional<FoundFm>, 1> entry{};
    if (context_.box.copyFm(place, entry) == 0) {
        return ScanStep::Failed;
    }
    return visit(place, entry.front()->frequency);
}

// uses-cert: stamp GOLD 4FE8-1388-EC5E-630D
StepStatus FmNameJob::visit(std::size_t place, FmFrequency frequency)
{
    const RadioStatus tuned = context_.radio.tuners.fm().tune(frequency);
    if (!tuned) {
        return skip(
            {frequency.frequency(), kOpFmTuneFreq, tuned.error()});
    }
    skips_.noteRead();
    visit_ = Visit{place, context_.clock.now()};
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 9904-39CF-FA33-6416
StepStatus FmNameJob::listen()
{
    // A failed read is tried again at the next turn.
    static_cast<void>(context_.identity.pollRds());
    if (const auto name = context_.identity.name()) {
        return leave(*name);
    }
    if (isOverdue()) {
        return leave(StationText{});
    }
    context_.delay.wait(kScanPollPeriod);
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 827B-E1ED-C2AA-BF3F
StepStatus FmNameJob::skip(const ScanFault& fault)
{
    order_->advance();
    context_.box.progress(namedShare(order_->visited(), order_->size()));
    return skips_.noteRefusal(fault);
}

// uses-cert: stamp GOLD DFA8-1B8B-BFC4-900E
StepStatus FmNameJob::leave(const StationText& name)
{
    const std::size_t place = visit_->place;
    context_.box.rename(place, name);
    order_->advance();
    visit_.reset();
    context_.box.progress(namedShare(order_->visited(), order_->size()));
    if (request_.kind == ScanKind::Find && name.contains(request_.name)) {
        match_ = place;
        return ScanStep::Done;
    }
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 0863-1789-5AD0-D283
bool FmNameJob::isOverdue() const
{
    const bool synced = context_.identity.presence() == RdsPresence::Synced;
    const auto wait = synced ? kNameWait : kNameSyncWait;
    return context_.clock.now() >= visit_->since + wait;
}

}  // namespace radio
