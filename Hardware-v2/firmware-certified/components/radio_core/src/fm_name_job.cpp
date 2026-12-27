// uses-cert: stamp-file GOLD 6842-0B21-5673-2E77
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

// uses-cert: stamp GOLD 8844-E098-DFCF-5270
FmNameJob::FmNameJob(const ScanContext& context,
                     const ScanRequest& request) noexcept
    : context_(context),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 3165-E9D8-C508-2BE2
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

// uses-cert: stamp GOLD 8AF5-C609-2421-A794
void FmNameJob::abort() noexcept
{
    visit_.reset();
}

// uses-cert: stamp GOLD F3CD-EE78-560D-8608
ScanTally FmNameJob::tally() const noexcept
{
    return {.steps = order_ ? order_->visited() : 0,
            .skipped = skips_.skipped(),
            .match = match_};
}

// uses-cert: stamp GOLD 064F-A244-6E03-90A6
StepStatus FmNameJob::open()
{
    const std::size_t place = *order_->next();
    std::array<std::optional<FoundFm>, 1> entry{};
    if (context_.box.copyFm(place, entry) == 0) {
        return ScanStep::Failed;
    }
    if (!context_.radio.tuners.fm().tune(entry.front()->frequency)) {
        return skip();
    }
    skips_.noteRead();
    visit_ = Visit{place, context_.clock.now()};
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD EC36-85C6-87AA-8275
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

// uses-cert: stamp GOLD 9349-6358-2D86-FE29
StepStatus FmNameJob::skip()
{
    order_->advance();
    context_.box.progress(namedShare(order_->visited(), order_->size()));
    return skips_.noteRefusal();
}

// uses-cert: stamp GOLD 5B95-FEFC-866D-3535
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

// uses-cert: stamp GOLD 4357-03B4-F17E-5270
bool FmNameJob::isOverdue() const
{
    const bool synced = context_.identity.presence() == RdsPresence::Synced;
    const auto wait = synced ? kNameWait : kNameSyncWait;
    return context_.clock.now() >= visit_->since + wait;
}

}  // namespace radio
