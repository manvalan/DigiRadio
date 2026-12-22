// uses-cert: stamp-file GOLD B5CA-73BE-AFAD-794C
/// @file
/// The reading of the names.

#include "radio/fm_name_job.hpp"

#include <array>

namespace radio {

namespace {

/// Share of the progress of a number of stations read out of all.
// uses-cert: stamp GOLD 8429-0DFC-BDB6-84CA
core::Ratio<core::percent> namedShare(std::size_t read, std::size_t all)
{
    const auto rest = kScanWholePercent - kScanCollectPercent;
    const auto done = static_cast<std::int32_t>(read) * rest /
                      static_cast<std::int32_t>(all);
    return core::Ratio<core::percent>{kScanCollectPercent + done};
}

/// The order of the listed stations; a Find examines at most its limit.
// uses-cert: stamp GOLD 087E-BE99-0929-7CD5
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

// uses-cert: stamp GOLD DF8A-9A66-5BBB-1239
FmNameJob::FmNameJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : context_(context),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD D693-BC9F-4078-D73A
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

// uses-cert: stamp GOLD ABB7-A1DA-C27A-9DB7
void FmNameJob::abort() noexcept
{
    visit_.reset();
}

// uses-cert: stamp GOLD 2754-3728-2C24-1ED3
ScanTally FmNameJob::tally() const noexcept
{
    return {.steps = order_ ? order_->visited() : 0, .match = match_};
}

// uses-cert: stamp GOLD 3B84-3D02-4298-70EC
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

// uses-cert: stamp GOLD 54C2-0802-0B61-C790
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

// uses-cert: stamp GOLD 5EF3-850E-6789-D468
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

// uses-cert: stamp GOLD 248C-63DE-C5EE-AF7E
bool FmNameJob::isOverdue() const
{
    const bool synced = context_.identity.presence() == RdsPresence::Synced;
    const auto wait = synced ? kNameWait : kNameSyncWait;
    return context_.clock.now() >= visit_->since + wait;
}

}  // namespace radio
