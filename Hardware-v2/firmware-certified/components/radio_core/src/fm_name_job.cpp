// uses-cert: stamp-file GOLD BC92-C544-489A-A68A
/// @file
/// The reading of the names.

#include "radio/fm_name_job.hpp"

#include <array>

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

// uses-cert: stamp GOLD EF07-CF66-88B3-4388
FmNameJob::FmNameJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : context_(context),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 00F1-DB59-800B-FD0F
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
    return order_->next() ? open() : StepStatus{ScanStep::Done};
}

// uses-cert: stamp GOLD CF86-D0C1-E807-81C2
void FmNameJob::abort() noexcept
{
    visit_.reset();
}

// uses-cert: stamp GOLD C2A1-2C1E-5189-D387
ScanTally FmNameJob::tally() const noexcept
{
    return {.steps = order_ ? order_->visited() : 0, .match = match_};
}

// uses-cert: stamp GOLD E6A2-AC58-4375-E43C
StepStatus FmNameJob::open()
{
    const std::size_t place = *order_->next();
    std::array<std::optional<FoundFm>, 1> entry{};
    if (context_.box.copyFm(place, entry) == 0 ||
        !context_.radio.tuners.fm().tune(entry.front()->frequency)) {
        return ScanStep::Failed;
    }
    visit_ = Visit{place, context_.clock.now()};
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 6499-6B61-2B3A-D68A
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

// uses-cert: stamp GOLD D0E7-EC97-2349-F273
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

// uses-cert: stamp GOLD 6CDA-BC08-B26A-499A
bool FmNameJob::isOverdue() const
{
    const bool synced = context_.identity.presence() == RdsPresence::Synced;
    const auto wait = synced ? kNameWait : kNameSyncWait;
    return context_.clock.now() >= visit_->since + wait;
}

}  // namespace radio
